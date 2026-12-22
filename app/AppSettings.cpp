#include "AppSettings.h"

#include <QProcessEnvironment>

#include <algorithm>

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
    fontFamily_ = QStringLiteral("Noto Sans Arabic");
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

void AppSettings::setBundledFontFamily(const QString& family) {
    if (family.isEmpty() || fontFamily_ == family) return;
    fontFamily_ = family;
    emit fontFamilyChanged();
}
