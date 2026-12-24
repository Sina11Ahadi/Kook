#pragma once

#include "kook/theory/tuning.hpp"
#include "kook/tuner_engine.hpp"

#include <QAudioDevice>
#include <QAudioFormat>
#include <QAudioSource>
#include <QElapsedTimer>
#include <QIODevice>
#include <QMediaDevices>
#include <QObject>
#include <QString>
#include <QThread>
#include <QVariantList>
#include <QVector>

#include <memory>

Q_DECLARE_METATYPE(kook::Reading)
Q_DECLARE_METATYPE(kook::theory::Tuning)

class DspWorker : public QObject {
    Q_OBJECT
public:
    explicit DspWorker(QObject* parent = nullptr);

public slots:
    void setSampleRate(double sr);
    void setTuning(const kook::theory::Tuning& tuning);
    void setA4(double hz);
    void setKoronCents(double cents);
    void setGateDb(double db);
    void setLockedPosition(const QString& posId);
    void processSamples(const QVector<float>& mono);
    void resetEngine();

signals:
    void readingReady(const kook::Reading& reading);

private:
    kook::TunerEngine engine_;
    QElapsedTimer throttleTimer_;
};

class AudioInput : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(bool hasMicrophone READ hasMicrophone NOTIFY devicesChanged)
    Q_PROPERTY(bool permissionDenied READ permissionDenied NOTIFY permissionDeniedChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorMessageChanged)
    Q_PROPERTY(QVariantList inputDevices READ inputDevices NOTIFY devicesChanged)
    Q_PROPERTY(QString activeDeviceId READ activeDeviceId NOTIFY activeDeviceChanged)

public:
    explicit AudioInput(QObject* parent = nullptr);
    ~AudioInput() override;

    bool active() const { return active_; }
    bool hasMicrophone() const { return !mediaDevices_->audioInputs().isEmpty(); }
    bool permissionDenied() const { return permissionDenied_; }
    QString errorMessage() const { return errorMessage_; }
    QVariantList inputDevices() const;
    QString activeDeviceId() const { return activeDeviceId_; }
    double sampleRate() const { return format_.sampleRate() > 0 ? static_cast<double>(format_.sampleRate()) : 48000.0; }

    Q_INVOKABLE void requestPermissionAndStart(const QString& deviceId = QString());
    void start(const QString& deviceId = QString());
    void stop();

    void updateTuning(const kook::theory::Tuning& tuning);
    void updateA4(double hz);
    void updateKoronCents(double cents);
    void updateGateDb(double db);
    void updateLockedPosition(const QString& posId);
    void resetEngine();

signals:
    void activeChanged();
    void devicesChanged();
    void permissionDeniedChanged();
    void errorMessageChanged();
    void activeDeviceChanged();
    void readingReady(const kook::Reading& reading);

    // Internal queued signals to worker thread
    void workerSetSampleRate(double sr);
    void workerSetTuning(const kook::theory::Tuning& tuning);
    void workerSetA4(double hz);
    void workerSetKoronCents(double cents);
    void workerSetGateDb(double db);
    void workerSetLockedPosition(const QString& posId);
    void workerProcessSamples(const QVector<float>& mono);
    void workerResetEngine();

private slots:
    void onReadyRead();
    void onAudioDevicesChanged();
    void onAudioStateChanged(QAudio::State state);

private:
    QAudioDevice findDevice(const QString& deviceId) const;
    void convertToMonoFloat(const QByteArray& raw, QVector<float>& out) const;
    void setError(const QString& msg);
    void setPermissionDenied(bool denied);

    QMediaDevices* mediaDevices_ = nullptr;
    QThread workerThread_;
    DspWorker* worker_ = nullptr;

    std::unique_ptr<QAudioSource> audioSource_;
    QIODevice* ioDevice_ = nullptr;
    QAudioFormat format_;

    bool active_ = false;
    bool permissionDenied_ = false;
    QString activeDeviceId_;
    QString requestedDeviceId_;
    QString errorMessage_;
};
