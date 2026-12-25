#pragma once

#include <QObject>
#include <QSettings>
#include <QString>
#include <QVariantMap>

#include <array>

struct GuidedCheckpoint {
    bool valid = false;
    QString presetId;
    QString gushehId;
    int activeMode = 1; // 0=Free, 1=Guided, 2=Retune Diff
    int step = 0;       // 0..26
    QVariantMap statuses;               // posId -> int status (0..3)
    QVariantMap cents;                  // posId -> double lastCents
    std::array<double, 10> midHz{};     // 1..9
    std::array<int, 10> bridgeAdvice{}; // 1..9
    std::array<double, 10> bridgeErr{}; // 1..9
};

class AppSettings : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(bool isPersian READ isPersian NOTIFY languageChanged)
    Q_PROPERTY(int noteScheme READ noteScheme WRITE setNoteScheme NOTIFY noteSchemeChanged)
    Q_PROPERTY(double a4Hz READ a4Hz WRITE setA4Hz NOTIFY a4HzChanged)
    Q_PROPERTY(double koronCents READ koronCents WRITE setKoronCents NOTIFY koronCentsChanged)
    Q_PROPERTY(double gateDb READ gateDb WRITE setGateDb NOTIFY gateDbChanged)
    Q_PROPERTY(QString audioDeviceId READ audioDeviceId WRITE setAudioDeviceId NOTIFY audioDeviceIdChanged)
    Q_PROPERTY(bool lowAtBottom READ lowAtBottom WRITE setLowAtBottom NOTIFY lowAtBottomChanged)
    Q_PROPERTY(QString lastPresetId READ lastPresetId WRITE setLastPresetId NOTIFY lastPresetIdChanged)
    Q_PROPERTY(QString lastGushehId READ lastGushehId WRITE setLastGushehId NOTIFY lastGushehIdChanged)
    Q_PROPERTY(int lastActiveMode READ lastActiveMode WRITE setLastActiveMode NOTIFY lastActiveModeChanged)
    Q_PROPERTY(QString fontFamily READ fontFamily NOTIFY fontFamilyChanged)

public:
    explicit AppSettings(QObject* parent = nullptr);

    QString language() const { return language_; }
    void setLanguage(const QString& lang);

    bool isPersian() const { return language_ == QStringLiteral("fa"); }

    // 0 = Solfege (Do Re Mi / دو ر می), 1 = Letter (C D E)
    int noteScheme() const { return noteScheme_; }
    void setNoteScheme(int scheme);

    double a4Hz() const { return a4Hz_; }
    void setA4Hz(double hz);

    double koronCents() const { return koronCents_; }
    void setKoronCents(double cents);

    double gateDb() const { return gateDb_; }
    void setGateDb(double db);

    QString audioDeviceId() const { return audioDeviceId_; }
    void setAudioDeviceId(const QString& id);

    bool lowAtBottom() const { return lowAtBottom_; }
    void setLowAtBottom(bool lowBottom);

    QString lastPresetId() const { return lastPresetId_; }
    void setLastPresetId(const QString& id);

    QString lastGushehId() const { return lastGushehId_; }
    void setLastGushehId(const QString& id);

    int lastActiveMode() const { return lastActiveMode_; }
    void setLastActiveMode(int mode);

    QString fontFamily() const { return fontFamily_; }
    void setBundledFontFamily(const QString& family);

    GuidedCheckpoint loadGuidedCheckpoint(const QString& presetId, const QString& gushehId) const;
    void saveGuidedCheckpoint(const GuidedCheckpoint& cp);
    void clearGuidedCheckpoint(const QString& presetId, const QString& gushehId);

signals:
    void languageChanged();
    void noteSchemeChanged();
    void a4HzChanged();
    void koronCentsChanged();
    void gateDbChanged();
    void audioDeviceIdChanged();
    void lowAtBottomChanged();
    void lastPresetIdChanged();
    void lastGushehIdChanged();
    void lastActiveModeChanged();
    void fontFamilyChanged();

private:
    QSettings settings_;
    QString language_;
    int noteScheme_ = 0;
    double a4Hz_ = 440.0;
    double koronCents_ = -50.0;
    double gateDb_ = -50.0;
    QString audioDeviceId_;
    bool lowAtBottom_ = true;
    QString lastPresetId_;
    QString lastGushehId_;
    int lastActiveMode_ = 0;
    QString fontFamily_;
};
