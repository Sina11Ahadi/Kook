#include "ToneGenerator.h"

#include <QAudioDevice>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace {
constexpr double kPi = 3.14159265358979323846;
}

ToneGenerator::ToneGenerator(QObject* parent)
    : QObject(parent), mediaDevices_(new QMediaDevices(this)) {
    repeatTimer_.setInterval(2200);
    connect(&repeatTimer_, &QTimer::timeout, this, &ToneGenerator::onRepeatTimeout);
}

ToneGenerator::~ToneGenerator() {
    stop();
}

void ToneGenerator::setAutoRepeat(bool repeat) {
    if (autoRepeat_ == repeat) return;
    autoRepeat_ = repeat;
    if (!autoRepeat_) {
        repeatTimer_.stop();
    } else if (playing_ && currentFreq_ > 10.0) {
        repeatTimer_.start();
    }
    emit autoRepeatChanged();
}

QByteArray ToneGenerator::synthesizeSanturPluck(double freqHz, const QAudioFormat& fmt, double durationSec) const {
    const int sr = std::max(8000, fmt.sampleRate());
    const int channels = std::max(1, fmt.channelCount());
    const int frames = static_cast<int>(sr * durationSec);
    const double decaySec = (freqHz < 300.0) ? 0.95 : (freqHz < 650.0 ? 0.72 : 0.52);
    const double B = 8e-5; // mild metallic string stiffness

    QByteArray out;
    out.resize(frames * fmt.bytesPerFrame());
    char* ptr = out.data();

    for (int i = 0; i < frames; ++i) {
        const double t = static_cast<double>(i) / sr;
        const double attack = std::min(1.0, t / 0.004);
        const double fadeOut = (t > durationSec - 0.05) ? std::max(0.0, (durationSec - t) / 0.05) : 1.0;

        double sample = 0.0;
        for (int h = 1; h <= 7; ++h) {
            const double fh = freqHz * h * std::sqrt(1.0 + B * h * h);
            if (fh >= sr * 0.45) break;
            const double amp = (1.0 / std::pow(static_cast<double>(h), 1.25)) *
                               std::exp(-t * (1.0 + (h - 1) * 0.85) / decaySec);
            sample += amp * std::sin(2.0 * kPi * fh * t);
        }
        sample = std::clamp(sample * 0.30 * attack * fadeOut, -0.95, 0.95);

        for (int ch = 0; ch < channels; ++ch) {
            const int idx = i * channels + ch;
            switch (fmt.sampleFormat()) {
                case QAudioFormat::Float: {
                    float v = static_cast<float>(sample);
                    std::memcpy(ptr + idx * sizeof(float), &v, sizeof(float));
                    break;
                }
                case QAudioFormat::Int16: {
                    int16_t v = static_cast<int16_t>(sample * 32767.0);
                    std::memcpy(ptr + idx * sizeof(int16_t), &v, sizeof(int16_t));
                    break;
                }
                case QAudioFormat::Int32: {
                    int32_t v = static_cast<int32_t>(sample * 2147483647.0);
                    std::memcpy(ptr + idx * sizeof(int32_t), &v, sizeof(int32_t));
                    break;
                }
                case QAudioFormat::UInt8: {
                    uint8_t v = static_cast<uint8_t>(std::clamp((sample * 127.0) + 128.0, 0.0, 255.0));
                    ptr[idx] = static_cast<char>(v);
                    break;
                }
                default:
                    break;
            }
        }
    }
    return out;
}

void ToneGenerator::playFrequency(double freqHz) {
    if (freqHz < 50.0 || freqHz > 4000.0) return;

    const QAudioDevice dev = mediaDevices_->defaultAudioOutput();
    if (dev.isNull()) return;

    QAudioFormat desired;
    desired.setSampleRate(48000);
    desired.setChannelCount(1);
    desired.setSampleFormat(QAudioFormat::Float);
    const QAudioFormat fmt = dev.isFormatSupported(desired) ? desired : dev.preferredFormat();
    if (fmt.sampleFormat() == QAudioFormat::Unknown || fmt.bytesPerFrame() <= 0) return;

    if (audioSink_) {
        disconnect(audioSink_.get(), nullptr, this, nullptr);
        audioSink_->stop();
        audioSink_.reset();
    }
    buffer_.close();

    pcmData_ = synthesizeSanturPluck(freqHz, fmt, 1.8);
    buffer_.setData(pcmData_);
    buffer_.open(QIODevice::ReadOnly);

    audioSink_ = std::make_unique<QAudioSink>(dev, fmt);
    connect(audioSink_.get(), &QAudioSink::stateChanged, this, &ToneGenerator::onStateChanged);
    audioSink_->start(&buffer_);

    if (!qFuzzyCompare(currentFreq_, freqHz)) {
        currentFreq_ = freqHz;
        emit currentFrequencyChanged();
    }
    if (!playing_) {
        playing_ = true;
        emit playingChanged();
    }
    if (autoRepeat_) {
        repeatTimer_.start();
    }
}

void ToneGenerator::toggleFrequency(double freqHz) {
    if (playing_) {
        stop();
    } else {
        playFrequency(freqHz);
    }
}

void ToneGenerator::stop() {
    repeatTimer_.stop();
    if (audioSink_) {
        disconnect(audioSink_.get(), nullptr, this, nullptr);
        audioSink_->stop();
        audioSink_.reset();
    }
    buffer_.close();
    if (playing_) {
        playing_ = false;
        emit playingChanged();
    }
}

void ToneGenerator::onStateChanged(QAudio::State state) {
    if (state == QAudio::IdleState || state == QAudio::StoppedState) {
        if (!autoRepeat_) {
            stop();
        }
    }
}

void ToneGenerator::onRepeatTimeout() {
    if (autoRepeat_ && currentFreq_ > 10.0) {
        playFrequency(currentFreq_);
    } else {
        repeatTimer_.stop();
    }
}
