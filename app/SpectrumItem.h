#pragma once

#include <QQuickPaintedItem>
#include <QVector>

class SpectrumItem : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(double sampleRate READ sampleRate WRITE setSampleRate NOTIFY sampleRateChanged)
    Q_PROPERTY(double targetHz READ targetHz WRITE setTargetHz NOTIFY targetHzChanged)
    Q_PROPERTY(double measuredHz READ measuredHz WRITE setMeasuredHz NOTIFY measuredHzChanged)
    Q_PROPERTY(bool hasSignal READ hasSignal WRITE setHasSignal NOTIFY hasSignalChanged)

public:
    explicit SpectrumItem(QQuickItem* parent = nullptr);

    double sampleRate() const { return sampleRate_; }
    void setSampleRate(double sr);

    double targetHz() const { return targetHz_; }
    void setTargetHz(double hz);

    double measuredHz() const { return measuredHz_; }
    void setMeasuredHz(double hz);

    bool hasSignal() const { return hasSignal_; }
    void setHasSignal(bool has);

    void updateSpectrum(const std::vector<float>& dbBins, double sampleRate);
    void paint(QPainter* painter) override;

signals:
    void sampleRateChanged();
    void targetHzChanged();
    void measuredHzChanged();
    void hasSignalChanged();

private:
    QVector<float> bins_;
    double sampleRate_ = 48000.0;
    double targetHz_ = 0.0;
    double measuredHz_ = 0.0;
    bool hasSignal_ = false;
};
