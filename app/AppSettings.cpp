#include "AppSettings.h"

#include <QProcessEnvironment>
#include <QStringList>

#include <algorithm>

namespace {
QString checkpointGroupKey(const QString& presetId, const QString& gushehId) {
    return gushehId.isEmpty() ? presetId : (presetId + QStringLiteral("__") + gushehId);
}

GuidedCheckpoint readCheckpointFromGroup(QSettings& s) {
    GuidedCheckpoint cp;
    cp.valid = s.value(QStringLiteral("valid"), false).toBool();
    if (!cp.valid) return cp;

    cp.presetId = s.value(QStringLiteral("presetId")).toString();
    cp.gushehId = s.value(QStringLiteral("gushehId")).toString();
    cp.activeMode = std::clamp(s.value(QStringLiteral("activeMode"), 1).toInt(), 0, 2);
    cp.step = std::clamp(s.value(QStringLiteral("step"), 0).toInt(), 0, 26);

    // Qt's INI parser returns QStringList for unquoted comma-separated values.
    const auto readCsv = [&](const QString& key) -> QString {
        const QVariant v = s.value(key);
        const QString str = v.toString();
        if (!str.isEmpty()) return str;
        return v.toStringList().join(QLatin1Char(','));
    };

    // Flat string maps: "L1:1,M2:2" -> QVariantMap for reliable INI serialization
    const QString statusesStr = readCsv(QStringLiteral("statuses"));
    if (!statusesStr.isEmpty()) {
        const auto pairs = statusesStr.split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const auto& pair : pairs) {
            const auto kv = pair.split(QLatin1Char(':'));
            if (kv.size() == 2) {
                bool ok = false;
                const int st = kv[1].toInt(&ok);
                if (ok && st > 0 && st <= 3) cp.statuses.insert(kv[0], st);
            }
        }
    }
    const QString centsStr = readCsv(QStringLiteral("cents"));
    if (!centsStr.isEmpty()) {
        const auto pairs = centsStr.split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (const auto& pair : pairs) {
            const auto kv = pair.split(QLatin1Char(':'));
            if (kv.size() == 2) {
                bool ok = false;
                const double c = kv[1].toDouble(&ok);
                if (ok) cp.cents.insert(kv[0], c);
            }
        }
    }
    const auto loadDoubles = [&](const QString& key, std::array<double, 10>& arr) {
        const QStringList parts = readCsv(key).split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (int i = 0; i < parts.size() && i < 10; ++i) {
            bool ok = false;
            const double v = parts[i].toDouble(&ok);
            if (ok) arr[static_cast<size_t>(i)] = v;
        }
    };
    const auto loadInts = [&](const QString& key, std::array<int, 10>& arr) {
        const QStringList parts = readCsv(key).split(QLatin1Char(','), Qt::SkipEmptyParts);
        for (int i = 0; i < parts.size() && i < 10; ++i) {
            bool ok = false;
            const int v = parts[i].toInt(&ok);
            if (ok) arr[static_cast<size_t>(i)] = v;
        }
    };
    loadDoubles(QStringLiteral("midHz"), cp.midHz);
    loadInts(QStringLiteral("bridgeAdvice"), cp.bridgeAdvice);
    loadDoubles(QStringLiteral("bridgeErr"), cp.bridgeErr);
    if (cp.presetId.isEmpty()) {
        cp.valid = false;
    }
    return cp;
}
} // namespace

AppSettings::AppSettings(QObject* parent)
    : QObject(parent), settings_(QStringLiteral("Kook"), QStringLiteral("SanturTuner")) {
    language_ = settings_.value(QStringLiteral("language"), QStringLiteral("en")).toString();
    const QString envLang = QProcessEnvironment::systemEnvironment().value(QStringLiteral("KOOK_LANG"));
    if (envLang == QStringLiteral("fa") || envLang == QStringLiteral("en")) {
        language_ = envLang;
    }

    noteScheme_ = settings_.value(QStringLiteral("noteScheme"), 0).toInt();
    if (noteScheme_ != 0 && noteScheme_ != 1) noteScheme_ = 0;

    a4Hz_ = std::clamp(settings_.value(QStringLiteral("a4Hz"), 440.0).toDouble(), 415.0, 466.0);
    koronCents_ = std::clamp(settings_.value(QStringLiteral("koronCents"), -50.0).toDouble(), -65.0, -20.0);
    gateDb_ = std::clamp(settings_.value(QStringLiteral("gateDb"), -50.0).toDouble(), -70.0, -25.0);
    audioDeviceId_ = settings_.value(QStringLiteral("audioDeviceId"), QString()).toString();
    lowAtBottom_ = settings_.value(QStringLiteral("lowAtBottom"), true).toBool();
    lastPresetId_ = settings_.value(QStringLiteral("lastPresetId"), QStringLiteral("shur-g")).toString();
    lastGushehId_ = settings_.value(QStringLiteral("lastGushehId"), QString()).toString();
    lastActiveMode_ = std::clamp(settings_.value(QStringLiteral("lastActiveMode"), 0).toInt(), 0, 2);
    fontFamily_ = QStringLiteral("Noto Sans Arabic");

    // One-time migration of legacy global checkpoint into per-(presetId, gushehId) storage
    if (settings_.childGroups().contains(QStringLiteral("guidedCheckpoint"))) {
        settings_.beginGroup(QStringLiteral("guidedCheckpoint"));
        const GuidedCheckpoint legacy = readCheckpointFromGroup(settings_);
        settings_.endGroup();
        if (legacy.valid && !legacy.presetId.isEmpty()) {
            saveGuidedCheckpoint(legacy);
        }
        settings_.remove(QStringLiteral("guidedCheckpoint"));
        settings_.sync();
    }
}

void AppSettings::setLanguage(const QString& lang) {
    const QString normalized = (lang == QStringLiteral("fa")) ? QStringLiteral("fa") : QStringLiteral("en");
    if (language_ == normalized) return;
    language_ = normalized;
    settings_.setValue(QStringLiteral("language"), language_);
    emit languageChanged();
}

void AppSettings::setNoteScheme(int scheme) {
    const int s = (scheme == 1) ? 1 : 0;
    if (noteScheme_ == s) return;
    noteScheme_ = s;
    settings_.setValue(QStringLiteral("noteScheme"), noteScheme_);
    emit noteSchemeChanged();
}

void AppSettings::setA4Hz(double hz) {
    const double v = std::clamp(hz, 415.0, 466.0);
    if (qFuzzyCompare(a4Hz_, v)) return;
    a4Hz_ = v;
    settings_.setValue(QStringLiteral("a4Hz"), a4Hz_);
    emit a4HzChanged();
}

void AppSettings::setKoronCents(double cents) {
    const double v = std::clamp(cents, -65.0, -20.0);
    if (qFuzzyCompare(koronCents_, v)) return;
    koronCents_ = v;
    settings_.setValue(QStringLiteral("koronCents"), koronCents_);
    emit koronCentsChanged();
}

void AppSettings::setGateDb(double db) {
    const double v = std::clamp(db, -70.0, -25.0);
    if (qFuzzyCompare(gateDb_, v)) return;
    gateDb_ = v;
    settings_.setValue(QStringLiteral("gateDb"), gateDb_);
    emit gateDbChanged();
}

void AppSettings::setAudioDeviceId(const QString& id) {
    if (audioDeviceId_ == id) return;
    audioDeviceId_ = id;
    settings_.setValue(QStringLiteral("audioDeviceId"), audioDeviceId_);
    emit audioDeviceIdChanged();
}

void AppSettings::setLowAtBottom(bool lowBottom) {
    if (lowAtBottom_ == lowBottom) return;
    lowAtBottom_ = lowBottom;
    settings_.setValue(QStringLiteral("lowAtBottom"), lowAtBottom_);
    emit lowAtBottomChanged();
}

void AppSettings::setLastPresetId(const QString& id) {
    if (lastPresetId_ == id) return;
    lastPresetId_ = id;
    settings_.setValue(QStringLiteral("lastPresetId"), lastPresetId_);
    emit lastPresetIdChanged();
}

void AppSettings::setLastGushehId(const QString& id) {
    if (lastGushehId_ == id) return;
    lastGushehId_ = id;
    settings_.setValue(QStringLiteral("lastGushehId"), lastGushehId_);
    emit lastGushehIdChanged();
}

void AppSettings::setLastActiveMode(int mode) {
    const int m = std::clamp(mode, 0, 2);
    if (lastActiveMode_ != m) {
        lastActiveMode_ = m;
        settings_.setValue(QStringLiteral("lastActiveMode"), lastActiveMode_);
        settings_.sync();
        emit lastActiveModeChanged();
    } else if (settings_.value(QStringLiteral("lastActiveMode"), -1).toInt() != m) {
        settings_.setValue(QStringLiteral("lastActiveMode"), lastActiveMode_);
        settings_.sync();
    }
}

void AppSettings::setBundledFontFamily(const QString& family) {
    if (family.isEmpty() || fontFamily_ == family) return;
    fontFamily_ = family;
    emit fontFamilyChanged();
}

GuidedCheckpoint AppSettings::loadGuidedCheckpoint(const QString& presetId, const QString& gushehId) const {
    if (presetId.isEmpty()) return GuidedCheckpoint{};
    auto& s = const_cast<QSettings&>(settings_);
    const QString groupPath = QStringLiteral("guidedCheckpoints/") + checkpointGroupKey(presetId, gushehId);
    s.beginGroup(groupPath);
    GuidedCheckpoint cp = readCheckpointFromGroup(s);
    s.endGroup();
    if (cp.valid && (cp.presetId != presetId || cp.gushehId != gushehId)) {
        cp.valid = false;
    }
    return cp;
}

void AppSettings::saveGuidedCheckpoint(const GuidedCheckpoint& cp) {
    if (cp.presetId.isEmpty()) return;
    const QString groupPath = QStringLiteral("guidedCheckpoints/") + checkpointGroupKey(cp.presetId, cp.gushehId);
    settings_.beginGroup(groupPath);
    settings_.setValue(QStringLiteral("valid"), cp.valid);
    settings_.setValue(QStringLiteral("presetId"), cp.presetId);
    settings_.setValue(QStringLiteral("gushehId"), cp.gushehId);
    settings_.setValue(QStringLiteral("activeMode"), std::clamp(cp.activeMode, 0, 2));
    settings_.setValue(QStringLiteral("step"), std::clamp(cp.step, 0, 26));

    QStringList statusParts;
    for (auto it = cp.statuses.constBegin(); it != cp.statuses.constEnd(); ++it) {
        statusParts << QStringLiteral("%1:%2").arg(it.key()).arg(it.value().toInt());
    }
    settings_.setValue(QStringLiteral("statuses"), statusParts.join(QLatin1Char(',')));

    QStringList centsParts;
    for (auto it = cp.cents.constBegin(); it != cp.cents.constEnd(); ++it) {
        centsParts << QStringLiteral("%1:%2").arg(it.key()).arg(it.value().toDouble(), 0, 'f', 2);
    }
    settings_.setValue(QStringLiteral("cents"), centsParts.join(QLatin1Char(',')));

    QStringList midParts, adviceParts, errParts;
    for (size_t i = 0; i < 10; ++i) {
        midParts << QString::number(cp.midHz[i], 'f', 3);
        adviceParts << QString::number(cp.bridgeAdvice[i]);
        errParts << QString::number(cp.bridgeErr[i], 'f', 2);
    }
    settings_.setValue(QStringLiteral("midHz"), midParts.join(QLatin1Char(',')));
    settings_.setValue(QStringLiteral("bridgeAdvice"), adviceParts.join(QLatin1Char(',')));
    settings_.setValue(QStringLiteral("bridgeErr"), errParts.join(QLatin1Char(',')));
    settings_.endGroup();
    settings_.sync();
}

void AppSettings::clearGuidedCheckpoint(const QString& presetId, const QString& gushehId) {
    if (presetId.isEmpty()) return;
    const QString groupPath = QStringLiteral("guidedCheckpoints/") + checkpointGroupKey(presetId, gushehId);
    settings_.remove(groupPath);
    settings_.sync();
}
