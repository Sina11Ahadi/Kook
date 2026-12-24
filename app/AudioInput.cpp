#include "AudioInput.h"

#include <QCoreApplication>
#include <QVariantMap>

#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
#include <QPermissions>
#endif

#include <algorithm>
#include <cstring>

DspWorker::DspWorker(QObject* parent)
    : QObject(parent), engine_(48000.0, 4096, 1024) {
    throttleTimer_.start();
}

void DspWorker::setSampleRate(double sr) {
    if (sr >= 8000.0 && sr <= 192000.0) {
        engine_.setSampleRate(sr);
    }
}

void DspWorker::setTuning(const kook::theory::Tuning& tuning) {
    engine_.setTuning(tuning);
}

void DspWorker::setA4(double hz) {
    engine_.setA4(hz);
}

void DspWorker::setKoronCents(double cents) {
    engine_.setKoronCents(cents);
}

void DspWorker::setGateDb(double db) {
    engine_.setGateDb(db);
}

void DspWorker::setLockedPosition(const QString& posId) {
    engine_.setLockedPosition(posId.toStdString());
}

void DspWorker::resetEngine() {
    engine_.reset();
}

void DspWorker::processSamples(const QVector<float>& mono) {
    if (mono.isEmpty()) return;
    auto readings = engine_.push(mono.constData(), static_cast<size_t>(mono.size()));
    if (readings.empty()) return;

    // Deliver onset events immediately; otherwise throttle UI updates to ~28 Hz (35 ms)
    const kook::Reading* last = &readings.back();
    bool hadOnset = false;
    for (const auto& r : readings) {
        if (r.onset) {
            hadOnset = true;
            break;
        }
    }
    if (hadOnset || throttleTimer_.elapsed() >= 35) {
        throttleTimer_.restart();
        emit readingReady(*last);
    }
}

AudioInput::AudioInput(QObject* parent)
    : QObject(parent), mediaDevices_(new QMediaDevices(this)), worker_(new DspWorker()) {
    qRegisterMetaType<kook::Reading>("kook::Reading");
    qRegisterMetaType<kook::theory::Tuning>("kook::theory::Tuning");

    worker_->moveToThread(&workerThread_);
    connect(&workerThread_, &QThread::finished, worker_, &QObject::deleteLater);

    connect(this, &AudioInput::workerSetSampleRate, worker_, &DspWorker::setSampleRate, Qt::QueuedConnection);
    connect(this, &AudioInput::workerSetTuning, worker_, &DspWorker::setTuning, Qt::QueuedConnection);
    connect(this, &AudioInput::workerSetA4, worker_, &DspWorker::setA4, Qt::QueuedConnection);
    connect(this, &AudioInput::workerSetKoronCents, worker_, &DspWorker::setKoronCents, Qt::QueuedConnection);
    connect(this, &AudioInput::workerSetGateDb, worker_, &DspWorker::setGateDb, Qt::QueuedConnection);
    connect(this, &AudioInput::workerSetLockedPosition, worker_, &DspWorker::setLockedPosition, Qt::QueuedConnection);
    connect(this, &AudioInput::workerProcessSamples, worker_, &DspWorker::processSamples, Qt::QueuedConnection);
    connect(this, &AudioInput::workerResetEngine, worker_, &DspWorker::resetEngine, Qt::QueuedConnection);
    connect(worker_, &DspWorker::readingReady, this, &AudioInput::readingReady, Qt::QueuedConnection);

    connect(mediaDevices_, &QMediaDevices::audioInputsChanged, this, &AudioInput::onAudioDevicesChanged);

    workerThread_.start();
}

AudioInput::~AudioInput() {
    stop();
    workerThread_.quit();
    workerThread_.wait(2000);
}

QVariantList AudioInput::inputDevices() const {
    QVariantList list;
    const auto devs = mediaDevices_->audioInputs();
    for (const auto& d : devs) {
        QVariantMap m;
        m.insert(QStringLiteral("id"), QString::fromUtf8(d.id().toBase64()));
        m.insert(QStringLiteral("description"), d.description());
        list.append(m);
    }
    return list;
}

QAudioDevice AudioInput::findDevice(const QString& deviceId) const {
    if (!deviceId.isEmpty()) {
        const QByteArray rawId = QByteArray::fromBase64(deviceId.toUtf8());
        const auto devs = mediaDevices_->audioInputs();
        for (const auto& d : devs) {
            if (d.id() == rawId) return d;
        }
    }
    return mediaDevices_->defaultAudioInput();
}

void AudioInput::setError(const QString& msg) {
    if (errorMessage_ == msg) return;
    errorMessage_ = msg;
    emit errorMessageChanged();
}

void AudioInput::setPermissionDenied(bool denied) {
    if (permissionDenied_ == denied) return;
    permissionDenied_ = denied;
    emit permissionDeniedChanged();
}

void AudioInput::requestPermissionAndStart(const QString& deviceId) {
    requestedDeviceId_ = deviceId;
#if QT_VERSION >= QT_VERSION_CHECK(6, 5, 0)
    QMicrophonePermission micPermission;
    switch (QCoreApplication::instance()->checkPermission(micPermission)) {
        case Qt::PermissionStatus::Undetermined:
            QCoreApplication::instance()->requestPermission(
                micPermission, this, [this, deviceId](const QPermission& permission) {
                    if (permission.status() == Qt::PermissionStatus::Granted) {
                        setPermissionDenied(false);
                        start(deviceId);
                    } else {
                        setPermissionDenied(true);
                        setError(tr("Microphone permission is required to tune your santur."));
                    }
                });
            return;
        case Qt::PermissionStatus::Denied:
            setPermissionDenied(true);
            setError(tr("Microphone permission denied. Tap Allow Mic or enable it in system settings."));
            return;
        case Qt::PermissionStatus::Granted:
            setPermissionDenied(false);
            break;
    }
#else
    setPermissionDenied(false);
#endif
    start(deviceId);
}

void AudioInput::start(const QString& deviceId) {
    stop();
    requestedDeviceId_ = deviceId;

    const QAudioDevice dev = findDevice(deviceId);
    if (dev.isNull()) {
        setError(tr("No microphone detected. Connect an input device to tune."));
        return;
    }

    QAudioFormat desired;
    desired.setSampleRate(48000);
    desired.setChannelCount(1);
    desired.setSampleFormat(QAudioFormat::Float);

    if (dev.isFormatSupported(desired)) {
        format_ = desired;
    } else {
        format_ = dev.preferredFormat();
        if (format_.sampleFormat() == QAudioFormat::Unknown ||
            format_.channelCount() <= 0 ||
            format_.sampleRate() <= 0) {
            setError(tr("Selected microphone reported an unsupported audio format."));
            return;
        }
    }

    emit workerSetSampleRate(static_cast<double>(format_.sampleRate()));
    emit workerResetEngine();

    audioSource_ = std::make_unique<QAudioSource>(dev, format_);
    audioSource_->setBufferSize(format_.sampleRate() * format_.bytesPerFrame() / 10);
    connect(audioSource_.get(), &QAudioSource::stateChanged, this, &AudioInput::onAudioStateChanged);

    ioDevice_ = audioSource_->start();
    if (!ioDevice_) {
        audioSource_.reset();
        setError(tr("Failed to open microphone stream."));
        return;
    }

    connect(ioDevice_, &QIODevice::readyRead, this, &AudioInput::onReadyRead);
    activeDeviceId_ = QString::fromUtf8(dev.id().toBase64());
    active_ = true;
    setError(QString());
    emit activeDeviceChanged();
    emit activeChanged();
}

void AudioInput::stop() {
    if (ioDevice_) {
        disconnect(ioDevice_, nullptr, this, nullptr);
        ioDevice_ = nullptr;
    }
    if (audioSource_) {
        audioSource_->stop();
        audioSource_.reset();
    }
    if (active_) {
        active_ = false;
        emit activeChanged();
    }
}

void AudioInput::updateTuning(const kook::theory::Tuning& tuning) {
    emit workerSetTuning(tuning);
}

void AudioInput::updateA4(double hz) {
    emit workerSetA4(hz);
}

void AudioInput::updateKoronCents(double cents) {
    emit workerSetKoronCents(cents);
}

void AudioInput::updateGateDb(double db) {
    emit workerSetGateDb(db);
}

void AudioInput::updateLockedPosition(const QString& posId) {
    emit workerSetLockedPosition(posId);
}

void AudioInput::resetEngine() {
    emit workerResetEngine();
}

void AudioInput::convertToMonoFloat(const QByteArray& raw, QVector<float>& out) const {
    const int channels = std::max(1, format_.channelCount());
    const int bpf = format_.bytesPerFrame();
    if (bpf <= 0) return;

    const int frames = raw.size() / bpf;
    if (frames <= 0) return;
    out.resize(frames);

    const char* ptr = raw.constData();
    switch (format_.sampleFormat()) {
        case QAudioFormat::Float: {
            for (int i = 0; i < frames; ++i) {
                double sum = 0.0;
                for (int ch = 0; ch < channels; ++ch) {
                    float v = 0.0f;
                    std::memcpy(&v, ptr + (i * channels + ch) * sizeof(float), sizeof(float));
                    sum += static_cast<double>(v);
                }
                out[i] = static_cast<float>(sum / channels);
            }
            break;
        }
        case QAudioFormat::Int16: {
            for (int i = 0; i < frames; ++i) {
                double sum = 0.0;
                for (int ch = 0; ch < channels; ++ch) {
                    int16_t v = 0;
                    std::memcpy(&v, ptr + (i * channels + ch) * sizeof(int16_t), sizeof(int16_t));
                    sum += static_cast<double>(v) / 32768.0;
                }
                out[i] = static_cast<float>(sum / channels);
            }
            break;
        }
        case QAudioFormat::Int32: {
            for (int i = 0; i < frames; ++i) {
                double sum = 0.0;
                for (int ch = 0; ch < channels; ++ch) {
                    int32_t v = 0;
                    std::memcpy(&v, ptr + (i * channels + ch) * sizeof(int32_t), sizeof(int32_t));
                    sum += static_cast<double>(v) / 2147483648.0;
                }
                out[i] = static_cast<float>(sum / channels);
            }
            break;
        }
        case QAudioFormat::UInt8: {
            for (int i = 0; i < frames; ++i) {
                double sum = 0.0;
                for (int ch = 0; ch < channels; ++ch) {
                    const auto v = static_cast<uint8_t>(ptr[i * channels + ch]);
                    sum += (static_cast<double>(v) - 128.0) / 128.0;
                }
                out[i] = static_cast<float>(sum / channels);
            }
            break;
        }
        default:
            out.clear();
            break;
    }
}

void AudioInput::onReadyRead() {
    if (!ioDevice_) return;
    const QByteArray raw = ioDevice_->readAll();
    if (raw.isEmpty()) return;

    QVector<float> mono;
    convertToMonoFloat(raw, mono);
    if (!mono.isEmpty()) {
        emit workerProcessSamples(mono);
    }
}

void AudioInput::onAudioDevicesChanged() {
    emit devicesChanged();
    if (!active_ && hasMicrophone()) {
        start(requestedDeviceId_);
    }
}

void AudioInput::onAudioStateChanged(QAudio::State state) {
    if (state == QAudio::StoppedState && audioSource_) {
        if (audioSource_->error() != QAudio::NoError) {
            setError(tr("Audio input stopped due to a microphone error."));
            active_ = false;
            emit activeChanged();
        }
    }
}
