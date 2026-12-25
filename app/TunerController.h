#pragma once

#include "AppSettings.h"
#include "AudioInput.h"
#include "SanturModel.h"
#include "SpectrumItem.h"
#include "kook/theory/gusheh.hpp"
#include "kook/theory/presets.hpp"
#include "kook/theory/tuning.hpp"

#include <QElapsedTimer>
#include <QObject>
#include <QString>
#include <QVariantList>

#include <array>

class TunerController : public QObject {
    Q_OBJECT
    Q_PROPERTY(SanturModel* santurModel READ santurModel CONSTANT)
    Q_PROPERTY(AudioInput* audioInput READ audioInput CONSTANT)

    // Preset selection
    Q_PROPERTY(int familyIndex READ familyIndex WRITE setFamilyIndex NOTIFY presetSelectionChanged)
    Q_PROPERTY(QString groupId READ groupId WRITE setGroupId NOTIFY presetSelectionChanged)
    Q_PROPERTY(QString presetId READ presetId WRITE setPresetId NOTIFY presetSelectionChanged)
    Q_PROPERTY(QString gushehId READ gushehId WRITE setGushehId NOTIFY presetSelectionChanged)
    Q_PROPERTY(QVariantList groupsForFamily READ groupsForFamily NOTIFY presetListsChanged)
    Q_PROPERTY(QVariantList tonicsForGroup READ tonicsForGroup NOTIFY presetListsChanged)
    Q_PROPERTY(QVariantList gushehsForGroup READ gushehsForGroup NOTIFY presetListsChanged)
    Q_PROPERTY(QString currentPresetTitle READ currentPresetTitle NOTIFY presetListsChanged)
    Q_PROPERTY(QString modalInfoText READ modalInfoText NOTIFY presetListsChanged)
    Q_PROPERTY(bool hasGushehs READ hasGushehs NOTIFY presetListsChanged)

    // Live reading
    Q_PROPERTY(bool hasSignal READ hasSignal NOTIFY readingChanged)
    Q_PROPERTY(bool isHolding READ isHolding NOTIFY readingChanged)
    Q_PROPERTY(double rmsDb READ rmsDb NOTIFY readingChanged)
    Q_PROPERTY(double measuredHz READ measuredHz NOTIFY readingChanged)
    Q_PROPERTY(double targetHz READ targetHz NOTIFY readingChanged)
    Q_PROPERTY(double cents READ cents NOTIFY readingChanged)
    Q_PROPERTY(int tuningState READ tuningState NOTIFY readingChanged)
    Q_PROPERTY(QString noteBase READ noteBase NOTIFY readingChanged)
    Q_PROPERTY(QString noteAccKey READ noteAccKey NOTIFY readingChanged)
    Q_PROPERTY(int noteOctave READ noteOctave NOTIFY readingChanged)
    Q_PROPERTY(QString matchedPosId READ matchedPosId NOTIFY readingChanged)
    Q_PROPERTY(QString matchedPosLabel READ matchedPosLabel NOTIFY readingChanged)
    Q_PROPERTY(bool isAmbiguous READ isAmbiguous NOTIFY readingChanged)
    Q_PROPERTY(QString lockedPosId READ lockedPosId NOTIFY lockedPosChanged)
    Q_PROPERTY(QString lockedPosLabel READ lockedPosLabel NOTIFY lockedPosChanged)

    // Beat meter
    Q_PROPERTY(bool hasBeat READ hasBeat NOTIFY readingChanged)
    Q_PROPERTY(double beatHz READ beatHz NOTIFY readingChanged)
    Q_PROPERTY(double beatSpreadCents READ beatSpreadCents NOTIFY readingChanged)

    // Modes: 0 = Free, 1 = Guided, 2 = Retune Diff
    Q_PROPERTY(int activeMode READ activeMode WRITE setActiveMode NOTIFY activeModeChanged)
    Q_PROPERTY(bool tuningStarted READ tuningStarted NOTIFY tuningStartedChanged)
    Q_PROPERTY(bool isResumingSession READ isResumingSession NOTIFY tuningStartedChanged)

    // Guided mode
    Q_PROPERTY(int guidedStepIndex READ guidedStepIndex NOTIFY guidedChanged)
    Q_PROPERTY(int guidedTotalSteps READ guidedTotalSteps CONSTANT)
    Q_PROPERTY(QString guidedPosId READ guidedPosId NOTIFY guidedChanged)
    Q_PROPERTY(QString guidedPosLabel READ guidedPosLabel NOTIFY guidedChanged)
    Q_PROPERTY(QString guidedPhaseLabel READ guidedPhaseLabel NOTIFY guidedChanged)
    Q_PROPERTY(QString guidedNoteBase READ guidedNoteBase NOTIFY guidedChanged)
    Q_PROPERTY(QString guidedNoteAccKey READ guidedNoteAccKey NOTIFY guidedChanged)
    Q_PROPERTY(int guidedNoteOctave READ guidedNoteOctave NOTIFY guidedChanged)
    Q_PROPERTY(double guidedHoldProgress READ guidedHoldProgress NOTIFY guidedChanged)
    Q_PROPERTY(bool guidedIsBridgeCheck READ guidedIsBridgeCheck NOTIFY guidedChanged)
    Q_PROPERTY(int bridgeAdviceCode READ bridgeAdviceCode NOTIFY guidedChanged)
    Q_PROPERTY(double bridgeOctaveErrorCents READ bridgeOctaveErrorCents NOTIFY guidedChanged)
    Q_PROPERTY(QString bridgeAdviceText READ bridgeAdviceText NOTIFY guidedChanged)
    Q_PROPERTY(bool hasGuidedCheckpoint READ hasGuidedCheckpoint NOTIFY guidedChanged)
    Q_PROPERTY(int guidedCheckpointStep READ guidedCheckpointStep NOTIFY guidedChanged)
    Q_PROPERTY(QString guidedCheckpointSummary READ guidedCheckpointSummary NOTIFY guidedChanged)
    Q_PROPERTY(bool canResumeGuidedCheckpoint READ canResumeGuidedCheckpoint NOTIFY guidedChanged)

    // Retune diff
    Q_PROPERTY(QVariantList allPresetChoices READ allPresetChoices NOTIFY presetListsChanged)
    Q_PROPERTY(QString compareFromPresetId READ compareFromPresetId WRITE setCompareFromPresetId NOTIFY retuneDiffChanged)
    Q_PROPERTY(QVariantList retuneDiffList READ retuneDiffList NOTIFY retuneDiffChanged)
    Q_PROPERTY(int retuneDiffCount READ retuneDiffCount NOTIFY retuneDiffChanged)

    // Convenience reference tone target
    Q_PROPERTY(double referenceTargetHz READ referenceTargetHz NOTIFY readingChanged)

public:
    explicit TunerController(AppSettings* settings, QObject* parent = nullptr);
    ~TunerController() override;

    SanturModel* santurModel() { return &santurModel_; }
    AudioInput* audioInput() { return &audioInput_; }
    Q_INVOKABLE void setSpectrumItem(QObject* item);

    int familyIndex() const { return familyIndex_; }
    void setFamilyIndex(int idx);

    QString groupId() const { return groupId_; }
    void setGroupId(const QString& gid);

    QString presetId() const { return presetId_; }
    void setPresetId(const QString& pid);

    QString gushehId() const { return gushehId_; }
    void setGushehId(const QString& gid);

    QVariantList groupsForFamily() const;
    QVariantList tonicsForGroup() const;
    QVariantList gushehsForGroup() const;
    QString currentPresetTitle() const;
    QString modalInfoText() const;
    bool hasGushehs() const;

    bool hasSignal() const { return hasSignal_; }
    bool isHolding() const { return isHolding_; }
    double rmsDb() const { return rmsDb_; }
    double measuredHz() const { return measuredHz_; }
    double targetHz() const { return targetHz_; }
    double cents() const { return cents_; }
    int tuningState() const { return tuningState_; }
    QString noteBase() const { return noteBase_; }
    QString noteAccKey() const { return noteAccKey_; }
    int noteOctave() const { return noteOctave_; }
    QString matchedPosId() const { return matchedPosId_; }
    QString matchedPosLabel() const { return matchedPosLabel_; }
    bool isAmbiguous() const { return isAmbiguous_; }
    QString lockedPosId() const { return lockedPosId_; }
    QString lockedPosLabel() const;

    bool hasBeat() const { return hasBeat_; }
    double beatHz() const { return beatHz_; }
    double beatSpreadCents() const { return beatSpreadCents_; }

    int activeMode() const { return activeMode_; }
    void setActiveMode(int mode);
    bool tuningStarted() const { return tuningStarted_; }
    bool isResumingSession() const { return hasStartedOnce_; }

    int guidedStepIndex() const { return guidedStep_; }
    int guidedTotalSteps() const { return 27; }
    QString guidedPosId() const;
    QString guidedPosLabel() const;
    QString guidedPhaseLabel() const;
    QString guidedNoteBase() const;
    QString guidedNoteAccKey() const;
    int guidedNoteOctave() const;
    double guidedHoldProgress() const { return guidedHoldProgress_; }
    bool guidedIsBridgeCheck() const { return guidedStep_ >= 18; }
    int bridgeAdviceCode() const { return bridgeAdviceCode_; }
    double bridgeOctaveErrorCents() const { return bridgeOctaveErrorCents_; }
    QString bridgeAdviceText() const { return bridgeAdviceText_; }
    bool hasGuidedCheckpoint() const;
    int guidedCheckpointStep() const { return checkpoint_.step; }
    QString guidedCheckpointSummary() const;
    bool canResumeGuidedCheckpoint() const;

    QVariantList allPresetChoices() const;
    QString compareFromPresetId() const { return compareFromPresetId_; }
    void setCompareFromPresetId(const QString& pid);
    QVariantList retuneDiffList() const { return retuneDiffList_; }
    int retuneDiffCount() const { return retuneDiffList_.size(); }

    double referenceTargetHz() const;

    Q_INVOKABLE void toggleLockPosition(const QString& posId);
    Q_INVOKABLE void clearLock();
    Q_INVOKABLE void guidedNext();
    Q_INVOKABLE void guidedPrev();
    Q_INVOKABLE void guidedRestart();
    Q_INVOKABLE void saveGuidedCheckpoint();
    Q_INVOKABLE void resumeGuidedCheckpoint();
    Q_INVOKABLE void clearGuidedCheckpoint();
    Q_INVOKABLE void clearStatuses();
    Q_INVOKABLE void startAudio();
    Q_INVOKABLE void retryAudioPermission();

signals:
    void presetSelectionChanged();
    void presetListsChanged();
    void readingChanged();
    void lockedPosChanged();
    void activeModeChanged();
    void tuningStartedChanged();
    void guidedChanged();
    void retuneDiffChanged();

private slots:
    void onReadingReady(const kook::Reading& reading);
    void onSettingsChanged();
    void onApplicationStateChanged(Qt::ApplicationState state);

private:
    kook::theory::Lang currentLang() const;
    kook::theory::NoteScheme currentScheme() const;
    void applyCurrentTuning(bool recordPrevious = false);
    void rebuildRetuneDiff();
    void updateNoteDisplayForPos(const QString& posId);
    void applyGuidedStepLock();
    void handleGuidedReading(const kook::Reading& r);
    void persistCheckpoint();
    void saveCurrentGuidedProgressIfNeeded();
    void syncCheckpointForCurrentMode();
    QString posIdForGuidedStep(int step) const;
    QString formatLocalizedPos(const QString& posId) const;
    QString formatTonicLabel(const kook::theory::Preset& p) const;

    AppSettings* settings_ = nullptr;
    AudioInput audioInput_;
    SanturModel santurModel_;
    SpectrumItem* spectrumItem_ = nullptr;

    int familyIndex_ = 0;
    QString groupId_;
    QString presetId_;
    QString gushehId_;
    QString compareFromPresetId_;

    kook::theory::Tuning currentTuning_;
    kook::theory::Tuning previousTuning_;
    bool hasPreviousTuning_ = false;
    QVariantList retuneDiffList_;

    bool hasSignal_ = false;
    bool isHolding_ = false;
    double rmsDb_ = -120.0;
    double measuredHz_ = 0.0;
    double targetHz_ = 0.0;
    double cents_ = 0.0;
    int tuningState_ = 0; // 0=idle, 1=inTune, 2=near, 3=off
    QString noteBase_;
    QString noteAccKey_ = QStringLiteral("natural");
    int noteOctave_ = 4;
    QString matchedPosId_;
    QString matchedPosLabel_;
    bool isAmbiguous_ = false;
    QString lockedPosId_;

    bool hasBeat_ = false;
    double beatHz_ = 0.0;
    double beatSpreadCents_ = 0.0;

    int activeMode_ = 0; // 0=Free, 1=Guided, 2=Retune Diff
    bool tuningStarted_ = false;
    bool hasStartedOnce_ = false;
    int guidedStep_ = 0;
    double guidedHoldProgress_ = 0.0;
    double guidedHoldAccumMs_ = 0.0;
    bool guidedHoldActive_ = false;
    bool guidedInGrace_ = false;
    bool guidedInSilence_ = false;
    QElapsedTimer guidedStepClock_;
    QElapsedTimer guidedGraceTimer_;
    QElapsedTimer guidedSilenceTimer_;
    std::array<double, 10> measuredMidHz_{}; // indexed 1..9
    int bridgeAdviceCode_ = 0;
    double bridgeOctaveErrorCents_ = 0.0;
    QString bridgeAdviceText_;
    GuidedCheckpoint checkpoint_;
};
