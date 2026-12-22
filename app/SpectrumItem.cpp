#include "SpectrumItem.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>
#include <cmath>

SpectrumItem::SpectrumItem(QQuickItem* parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    setOpaquePainting(false);
}

void SpectrumItem::setSampleRate(double sr) {
    if (qFuzzyCompare(sampleRate_, sr)) return;
    sampleRate_ = sr;
    emit sampleRateChanged();
    update();
}

void SpectrumItem::setTargetHz(double hz) {
    if (qFuzzyCompare(targetHz_, hz)) return;
    targetHz_ = hz;
    emit targetHzChanged();
    update();
}

void SpectrumItem::setMeasuredHz(double hz) {
    if (qFuzzyCompare(measuredHz_, hz)) return;
    measuredHz_ = hz;
    emit measuredHzChanged();
    update();
}

void SpectrumItem::setHasSignal(bool has) {
    if (hasSignal_ == has) return;
    hasSignal_ = has;
    emit hasSignalChanged();
    update();
}

void SpectrumItem::updateSpectrum(const std::vector<float>& dbBins, double sampleRate) {
    if (dbBins.empty()) return;
    bins_.resize(static_cast<int>(dbBins.size()));
    std::copy(dbBins.begin(), dbBins.end(), bins_.begin());
    sampleRate_ = sampleRate;
    if (isVisible()) {
        update();
    }
}

void SpectrumItem::paint(QPainter* painter) {
    const double w = width();
    const double h = height();
    if (w < 20.0 || h < 20.0) return;

    const double padLeft = 10.0;
    const double padRight = 10.0;
    const double padTop = 10.0;
    const double padBottom = 20.0;
    const double plotW = w - padLeft - padRight;
    const double plotH = h - padTop - padBottom;

    const double minFreq = 100.0;
    const double maxFreq = 5000.0;
    const double logMin = std::log10(minFreq);
    const double logMax = std::log10(maxFreq);
    const double minDb = -95.0;
    const double maxDb = 0.0;

    auto freqToX = [&](double f) {
        const double lf = std::log10(std::clamp(f, minFreq, maxFreq));
        return padLeft + ((lf - logMin) / (logMax - logMin)) * plotW;
    };
    auto dbToY = [&](double db) {
        const double c = std::clamp(db, minDb, maxDb);
        return padTop + (1.0 - (c - minDb) / (maxDb - minDb)) * plotH;
    };

    // Subtle background grid
    painter->setPen(QPen(QColor(255, 255, 255, 22), 1.0));
    QFont labelFont = painter->font();
    labelFont.setPixelSize(10);
    painter->setFont(labelFont);

    const double gridFreqs[] = {100, 200, 440, 1000, 2000, 4000};
    const char* gridLabels[] = {"100", "200", "440", "1k", "2k", "4k"};
    for (int i = 0; i < 6; ++i) {
        const double x = freqToX(gridFreqs[i]);
        painter->setPen(QPen(QColor(255, 255, 255, 22), 1.0));
        painter->drawLine(QPointF(x, padTop), QPointF(x, padTop + plotH));
        painter->setPen(QColor(170, 178, 190, 170));
        painter->drawText(QRectF(x - 18, padTop + plotH + 2, 36, 16), Qt::AlignCenter, QString::fromLatin1(gridLabels[i]));
    }

    // Horizontal dB lines
    painter->setPen(QPen(QColor(255, 255, 255, 16), 1.0));
    for (double db : {-20.0, -40.0, -60.0, -80.0}) {
        const double y = dbToY(db);
        painter->drawLine(QPointF(padLeft, y), QPointF(padLeft + plotW, y));
    }

    // Expected harmonic markers for targetHz
    if (targetHz_ > 50.0) {
        for (int k = 1; k <= 6; ++k) {
            const double fh = targetHz_ * k;
            if (fh < minFreq || fh > maxFreq) continue;
            const double x = freqToX(fh);
            QPen pen(k == 1 ? QColor(212, 163, 89, 200) : QColor(212, 163, 89, 95),
                     k == 1 ? 1.8 : 1.0,
                     k == 1 ? Qt::SolidLine : Qt::DashLine);
            painter->setPen(pen);
            painter->drawLine(QPointF(x, padTop), QPointF(x, padTop + plotH));
        }
    }

    // Live spectrum fill & line
    if (bins_.size() > 4 && sampleRate_ > 1000.0) {
        const size_t fftSize = static_cast<size_t>(bins_.size() - 1) * 2;
        const double binHz = sampleRate_ / static_cast<double>(fftSize);
        const int numCols = std::max(60, std::min(320, static_cast<int>(plotW)));

        QPainterPath linePath;
        QPainterPath fillPath;
        fillPath.moveTo(padLeft, padTop + plotH);

        for (int c = 0; c <= numCols; ++c) {
            const double frac0 = static_cast<double>(c) / numCols;
            const double frac1 = static_cast<double>(c + 1) / numCols;
            const double f0 = std::pow(10.0, logMin + frac0 * (logMax - logMin));
            const double f1 = std::pow(10.0, logMin + frac1 * (logMax - logMin));
            const int maxBin = static_cast<int>(bins_.size()) - 1;
            const int b0 = std::clamp(static_cast<int>(std::floor(f0 / binHz)), 1, maxBin);
            const int b1 = std::clamp(static_cast<int>(std::ceil(f1 / binHz)), b0, maxBin);

            float peak = -120.0f;
            for (int b = b0; b <= b1; ++b) {
                if (bins_[b] > peak) peak = bins_[b];
            }
            const double x = padLeft + frac0 * plotW;
            const double y = dbToY(peak);
            if (c == 0) {
                linePath.moveTo(x, y);
            } else {
                linePath.lineTo(x, y);
            }
            fillPath.lineTo(x, y);
        }
        fillPath.lineTo(padLeft + plotW, padTop + plotH);
        fillPath.closeSubpath();

        QLinearGradient grad(0, padTop, 0, padTop + plotH);
        grad.setColorAt(0.0, QColor(46, 204, 113, 120));
        grad.setColorAt(0.55, QColor(212, 163, 89, 70));
        grad.setColorAt(1.0, QColor(212, 163, 89, 10));
        painter->fillPath(fillPath, grad);

        painter->setPen(QPen(QColor(229, 192, 123, 230), 1.6));
        painter->drawPath(linePath);
    }

    // Active measured fundamental marker
    if (hasSignal_ && measuredHz_ >= minFreq && measuredHz_ <= maxFreq) {
        const double x = freqToX(measuredHz_);
        painter->setPen(QPen(QColor(46, 204, 113, 230), 2.0));
        painter->drawLine(QPointF(x, padTop), QPointF(x, padTop + plotH));
    }
}
