#pragma once

#include <QAudioFormat>
#include <QAudioSink>
#include <QBuffer>
#include <QByteArray>
#include <QMediaDevices>
#include <QObject>
#include <QTimer>

#include <memory>

class ToneGenerator : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool playing READ playing NOTIFY playingChanged)
    Q_PROPERTY(bool autoRepeat READ autoRepeat WRITE setAutoRepeat NOTIFY autoRepeatChanged)
    Q_PROPERTY(double currentFrequency READ currentFrequency NOTIFY currentFrequencyChanged)

public:
    explicit ToneGenerator(QObject* parent = nullptr);
    ~ToneGenerator() override;

    bool playing() const { return playing_; }
    bool autoRepeat() const { return autoRepeat_; }
    void setAutoRepeat(bool repeat);
    double currentFrequency() const { return currentFreq_; }

    Q_INVOKABLE void playFrequency(double freqHz);
    Q_INVOKABLE void toggleFrequency(double freqHz);
    Q_INVOKABLE void stop();

signals:
    void playingChanged();
    void autoRepeatChanged();
    void currentFrequencyChanged();

private slots:
    void onStateChanged(QAudio::State state);
    void onRepeatTimeout();

private:
    QByteArray synthesizeSanturPluck(double freqHz, const QAudioFormat& fmt, double durationSec) const;

    QMediaDevices* mediaDevices_ = nullptr;
    std::unique_ptr<QAudioSink> audioSink_;
    QBuffer buffer_;
    QByteArray pcmData_;
    QTimer repeatTimer_;

    bool playing_ = false;
    bool autoRepeat_ = false;
    double currentFreq_ = 0.0;
};
