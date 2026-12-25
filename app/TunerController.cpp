#include "TunerController.h"

#include "kook/theory/note_names.hpp"
#include "kook/tuner_engine.hpp"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QSet>
#include <QVariantMap>

#include <algorithm>
#include <cmath>

using namespace kook::theory;

TunerController::TunerController(AppSettings* settings, QObject* parent)
    : QObject(parent), settings_(settings) {
    measuredMidHz_.fill(0.0);

    // Restore last preset & gusheh safely
    const QString savedPreset = settings_->lastPresetId();
    const Preset* p = findPreset(savedPreset.toStdString());
    if (!p) {
        p = findPreset("shur-g");
    }
    if (!p && !allPresets().empty()) {
        p = &allPresets().front();
    }
    if (p) {
        familyIndex_ = static_cast<int>(p->family);
        groupId_ = QString::fromStdString(p->groupId);
        presetId_ = QString::fromStdString(p->id);
        compareFromPresetId_ = QStringLiteral("mahur-c");
        if (compareFromPresetId_ == presetId_) {
            compareFromPresetId_ = QStringLiteral("shur-g");
        }
    }

    const QString savedGusheh = settings_->lastGushehId();
    if (!savedGusheh.isEmpty()) {
        const Gusheh* g = findGusheh(savedGusheh.toStdString());
        if (g && QString::fromStdString(g->parentGroupId) == groupId_) {
            gushehId_ = savedGusheh;
        }
    }

    connect(&audioInput_, &AudioInput::readingReady, this, &TunerController::onReadingReady);
    connect(settings_, &AppSettings::languageChanged, this, &TunerController::onSettingsChanged);
    connect(settings_, &AppSettings::noteSchemeChanged, this, &TunerController::onSettingsChanged);
    connect(settings_, &AppSettings::a4HzChanged, this, &TunerController::onSettingsChanged);
    connect(settings_, &AppSettings::koronCentsChanged, this, &TunerController::onSettingsChanged);
    connect(settings_, &AppSettings::gateDbChanged, this, [this]() {
        audioInput_.updateGateDb(settings_->gateDb());
    });
    connect(settings_, &AppSettings::audioDeviceIdChanged, this, [this]() {
        if (tuningStarted_) {
            audioInput_.start(settings_->audioDeviceId());
        }
    });

    if (auto* app = qobject_cast<QGuiApplication*>(QCoreApplication::instance())) {
        connect(app, &QGuiApplication::applicationStateChanged,
                this, &TunerController::onApplicationStateChanged);
    }

    activeMode_ = std::clamp(settings_->lastActiveMode(), 0, 2);
    applyCurrentTuning(false);
    syncCheckpointForCurrentMode();

    previousTuning_ = currentTuning_;
    if (const Preset* cmp = findPreset(compareFromPresetId_.toStdString())) {
        previousTuning_ = cmp->buildTuning();
        hasPreviousTuning_ = true;
    }
    rebuildRetuneDiff();
}

TunerController::~TunerController() {
    settings_->setLastActiveMode(activeMode_);
    settings_->setLastPresetId(presetId_);
    settings_->setLastGushehId(gushehId_);
    saveCurrentGuidedProgressIfNeeded();
}

void TunerController::startAudio() {
    const bool notify = (!tuningStarted_ || !hasStartedOnce_);
    tuningStarted_ = true;
    hasStartedOnce_ = true;
    if (notify) {
        emit tuningStartedChanged();
    }
    audioInput_.updateTuning(currentTuning_);
    audioInput_.updateA4(settings_->a4Hz());
    audioInput_.updateKoronCents(settings_->koronCents());
    audioInput_.updateGateDb(settings_->gateDb());
    audioInput_.updateLockedPosition(lockedPosId_);
    audioInput_.requestPermissionAndStart(settings_->audioDeviceId());
}

void TunerController::onApplicationStateChanged(Qt::ApplicationState state) {
    if (state != Qt::ApplicationSuspended && state != Qt::ApplicationHidden) {
        return;
    }

    // Flush mode & Guided progress immediately (Android may kill a backgrounded process).
    settings_->setLastActiveMode(activeMode_);
    settings_->setLastPresetId(presetId_);
    settings_->setLastGushehId(gushehId_);
    saveCurrentGuidedProgressIfNeeded();

    if (tuningStarted_) {
        audioInput_.stop();
        hasSignal_ = false;
        isHolding_ = false;
        tuningState_ = 0;
        hasBeat_ = false;
        santurModel_.setActiveCandidates({});
        guidedHoldActive_ = false;
        guidedInGrace_ = false;
        guidedInSilence_ = false;
        tuningStarted_ = false;
        emit tuningStartedChanged();
        emit readingChanged();
        emit guidedChanged();
    }
}

void TunerController::retryAudioPermission() {
    audioInput_.requestPermissionAndStart(settings_->audioDeviceId());
}

void TunerController::setSpectrumItem(QObject* item) {
    spectrumItem_ = qobject_cast<SpectrumItem*>(item);
}

Lang TunerController::currentLang() const {
    return settings_->isPersian() ? Lang::Fa : Lang::En;
}

NoteScheme TunerController::currentScheme() const {
    return settings_->noteScheme() == 1 ? NoteScheme::Letter : NoteScheme::Solfege;
}

QString TunerController::formatTonicLabel(const Preset& p) const {
    const Note n{p.tonicLetter, p.tonicAcc, 4};
    const auto fmt = NoteNames::format(n, currentLang(), currentScheme(), false, false);
    QString base = QString::fromStdString(fmt.base);
    if (n.acc != Acc::Natural) {
        if (currentLang() == Lang::Fa) {
            base += QStringLiteral(" ") + QString::fromStdString(NoteNames::accidentalWord(n.acc, Lang::Fa));
        } else {
            switch (n.acc) {
                case Acc::Flat:  base += QStringLiteral("♭"); break;
                case Acc::Koron: base += QStringLiteral(" koron"); break;
                case Acc::Sori:  base += QStringLiteral(" sori"); break;
                case Acc::Sharp: base += QStringLiteral("♯"); break;
                default: break;
            }
        }
    }
    return base;
}

QString TunerController::formatLocalizedPos(const QString& posId) const {
    return QString::fromStdString(NoteNames::positionLabel(posId.toStdString(), currentLang()));
}

void TunerController::setFamilyIndex(int idx) {
    idx = std::clamp(idx, 0, 2);
    if (familyIndex_ == idx) return;
    saveCurrentGuidedProgressIfNeeded();
    familyIndex_ = idx;
    const auto groups = groupsForFamily();
    if (!groups.isEmpty()) {
        groupId_ = groups.first().toMap().value(QStringLiteral("groupId")).toString();
        const auto tonics = tonicsForGroup();
        if (!tonics.isEmpty()) {
            presetId_ = tonics.first().toMap().value(QStringLiteral("presetId")).toString();
        }
    }
    gushehId_.clear();
    settings_->setLastPresetId(presetId_);
    settings_->setLastGushehId(gushehId_);
    applyCurrentTuning(true);
    syncCheckpointForCurrentMode();
    emit presetSelectionChanged();
    emit presetListsChanged();
}

void TunerController::setGroupId(const QString& gid) {
    if (groupId_ == gid) return;
    saveCurrentGuidedProgressIfNeeded();
    groupId_ = gid;
    const auto tonics = tonicsForGroup();
    if (!tonics.isEmpty()) {
        presetId_ = tonics.first().toMap().value(QStringLiteral("presetId")).toString();
    }
    gushehId_.clear();
    settings_->setLastPresetId(presetId_);
    settings_->setLastGushehId(gushehId_);
    applyCurrentTuning(true);
    syncCheckpointForCurrentMode();
    emit presetSelectionChanged();
    emit presetListsChanged();
}

void TunerController::setPresetId(const QString& pid) {
    if (presetId_ == pid) return;
    const Preset* p = findPreset(pid.toStdString());
    if (!p) return;
    saveCurrentGuidedProgressIfNeeded();
    presetId_ = pid;
    familyIndex_ = static_cast<int>(p->family);
    groupId_ = QString::fromStdString(p->groupId);
    if (!gushehId_.isEmpty()) {
        const Gusheh* g = findGusheh(gushehId_.toStdString());
        if (!g || QString::fromStdString(g->parentGroupId) != groupId_) {
            gushehId_.clear();
        }
    }
    settings_->setLastPresetId(presetId_);
    settings_->setLastGushehId(gushehId_);
    applyCurrentTuning(true);
    syncCheckpointForCurrentMode();
    emit presetSelectionChanged();
    emit presetListsChanged();
}

void TunerController::setGushehId(const QString& gid) {
    if (gushehId_ == gid) return;
    if (!gid.isEmpty()) {
        const Gusheh* g = findGusheh(gid.toStdString());
        if (!g || QString::fromStdString(g->parentGroupId) != groupId_) return;
    }
    saveCurrentGuidedProgressIfNeeded();
    gushehId_ = gid;
    settings_->setLastGushehId(gushehId_);
    applyCurrentTuning(true);
    syncCheckpointForCurrentMode();
    emit presetSelectionChanged();
    emit presetListsChanged();
}

QVariantList TunerController::groupsForFamily() const {
    const PresetFamily fam = static_cast<PresetFamily>(familyIndex_);
    QVariantList out;
    QSet<QString> seen;
    for (const auto& p : presetsByFamily(fam)) {
        const QString gid = QString::fromStdString(p.groupId);
        if (seen.contains(gid)) continue;
        seen.insert(gid);

        QString label;
        if (fam == PresetFamily::Western) {
            if (gid == QStringLiteral("major")) {
                label = settings_->isPersian() ? QStringLiteral("ماژور") : QStringLiteral("Major");
            } else if (gid == QStringLiteral("natural_minor")) {
                label = settings_->isPersian() ? QStringLiteral("مینور طبیعی") : QStringLiteral("Natural Minor");
            } else {
                label = settings_->isPersian() ? QStringLiteral("مینور هارمونیک") : QStringLiteral("Harmonic Minor");
            }
        } else {
            const QString full = settings_->isPersian()
                                     ? QString::fromStdString(p.nameFa)
                                     : QString::fromStdString(p.nameEn);
            // Strip tonic suffix for concise group display
            if (settings_->isPersian()) {
                if (gid == QStringLiteral("shur")) label = QStringLiteral("شور");
                else if (gid == QStringLiteral("nava")) label = QStringLiteral("نوا");
                else if (gid == QStringLiteral("homayoun")) label = QStringLiteral("همایون");
                else if (gid == QStringLiteral("segah")) label = QStringLiteral("سه‌گاه");
                else if (gid == QStringLiteral("chahargah")) label = QStringLiteral("چهارگاه");
                else if (gid == QStringLiteral("mahur")) label = QStringLiteral("ماهور");
                else if (gid == QStringLiteral("rast_panjgah")) label = QStringLiteral("راست‌پنجگاه");
                else if (gid == QStringLiteral("bayat_esfahan")) label = QStringLiteral("بیات اصفهان");
                else if (gid == QStringLiteral("abuata")) label = QStringLiteral("ابوعطا");
                else if (gid == QStringLiteral("dashti")) label = QStringLiteral("دشتی");
                else if (gid == QStringLiteral("bayat_tork")) label = QStringLiteral("بیات ترک");
                else if (gid == QStringLiteral("afshari")) label = QStringLiteral("افشاری");
                else label = full;
            } else {
                const int paren = full.indexOf(QLatin1Char('('));
                label = (paren > 0) ? full.left(paren).trimmed() : full;
            }
        }
        QVariantMap m;
        m.insert(QStringLiteral("groupId"), gid);
        m.insert(QStringLiteral("label"), label);
        out.append(m);
    }
    return out;
}

QVariantList TunerController::tonicsForGroup() const {
    QVariantList out;
    for (const auto& p : allPresets()) {
        if (QString::fromStdString(p.groupId) != groupId_) continue;
        QVariantMap m;
        m.insert(QStringLiteral("presetId"), QString::fromStdString(p.id));
        m.insert(QStringLiteral("label"), formatTonicLabel(p));
        out.append(m);
    }
    return out;
}

QVariantList TunerController::gushehsForGroup() const {
    QVariantList out;
    const auto list = kook::theory::gushehsForGroup(groupId_.toStdString());
    if (list.empty()) return out;

    QVariantMap base;
    base.insert(QStringLiteral("gushehId"), QString());
    base.insert(QStringLiteral("label"), tr("Base tuning"));
    out.append(base);

    for (const auto& g : list) {
        QVariantMap m;
        m.insert(QStringLiteral("gushehId"), QString::fromStdString(g.id));
        m.insert(QStringLiteral("label"), settings_->isPersian()
                                              ? QString::fromStdString(g.nameFa)
                                              : QString::fromStdString(g.nameEn));
        out.append(m);
    }
    return out;
}

bool TunerController::hasGushehs() const {
    return !kook::theory::gushehsForGroup(groupId_.toStdString()).empty();
}

QString TunerController::currentPresetTitle() const {
    const Preset* p = findPreset(presetId_.toStdString());
    if (!p) return {};
    QString title = settings_->isPersian()
                        ? QString::fromStdString(p->nameFa)
                        : QString::fromStdString(p->nameEn);
    if (!gushehId_.isEmpty()) {
        if (const Gusheh* g = findGusheh(gushehId_.toStdString())) {
            title += QStringLiteral(" — ") + (settings_->isPersian()
                                                  ? QString::fromStdString(g->nameFa)
                                                  : QString::fromStdString(g->nameEn));
        }
    }
    return title;
}

QString TunerController::modalInfoText() const {
    const Preset* p = findPreset(presetId_.toStdString());
    if (!p) return {};
    if (p->family == PresetFamily::Western) {
        return settings_->isPersian()
                   ? QStringLiteral("پایه (تونیک): %1").arg(formatTonicLabel(*p))
                   : QStringLiteral("Tonic: %1").arg(formatTonicLabel(*p));
    }

    int shahedDeg = p->roles.shahedDegree;
    int istDeg = p->roles.istDegree;
    const Gusheh* g = gushehId_.isEmpty() ? nullptr : findGusheh(gushehId_.toStdString());
    if (g) {
        if (g->shahedDegree > 0) shahedDeg = g->shahedDegree;
        if (g->istDegree > 0) istDeg = g->istDegree;
    }

    auto noteForDeg = [&](int deg) -> QString {
        if (deg < 1 || deg > 7) return QStringLiteral("—");
        Letter l = nextLetter(p->tonicLetter, deg - 1);
        // Look up accidental in current tuning (Middle register)
        int acc = Acc::Natural;
        for (const auto& pos : currentTuning_.layout().positions()) {
            if (pos.reg == Register::Middle && pos.letter == l) {
                acc = currentTuning_.accidentalFor(pos.id);
                break;
            }
        }
        const auto fmt = NoteNames::format(Note{l, acc, 4}, currentLang(), currentScheme(), false, false);
        return QString::fromStdString(fmt.plainText());
    };

    QStringList parts;
    parts << tr("Shahed: %1").arg(noteForDeg(shahedDeg));
    parts << tr("Ist: %1").arg(noteForDeg(istDeg));
    if (!p->roles.moteghayerDegrees.empty()) {
        QStringList mot;
        for (int d : p->roles.moteghayerDegrees) mot << noteForDeg(d);
        parts << tr("Moteghayer: %1").arg(mot.join(QStringLiteral(", ")));
    }
    return parts.join(QStringLiteral("   •   "));
}

QVariantList TunerController::allPresetChoices() const {
    QVariantList out;
    for (const auto& p : allPresets()) {
        QVariantMap m;
        m.insert(QStringLiteral("presetId"), QString::fromStdString(p.id));
        m.insert(QStringLiteral("label"), settings_->isPersian()
                                              ? QString::fromStdString(p.nameFa)
                                              : QString::fromStdString(p.nameEn));
        out.append(m);
    }
    return out;
}

void TunerController::setCompareFromPresetId(const QString& pid) {
    if (compareFromPresetId_ == pid) return;
    const Preset* p = findPreset(pid.toStdString());
    if (!p) return;
    compareFromPresetId_ = pid;
    previousTuning_ = p->buildTuning();
    hasPreviousTuning_ = true;
    rebuildRetuneDiff();
}

QString TunerController::lockedPosLabel() const {
    return lockedPosId_.isEmpty() ? QString() : formatLocalizedPos(lockedPosId_);
}

double TunerController::referenceTargetHz() const {
    if (!lockedPosId_.isEmpty()) {
        const double f = santurModel_.targetFreqFor(lockedPosId_);
        if (f > 10.0) return f;
    }
    if (targetHz_ > 10.0) return targetHz_;
    return santurModel_.targetFreqFor(QStringLiteral("M3")); // fallback G4
}

void TunerController::applyCurrentTuning(bool recordPrevious) {
    const Preset* p = findPreset(presetId_.toStdString());
    if (!p) return;

    if (recordPrevious) {
        previousTuning_ = currentTuning_;
        hasPreviousTuning_ = true;
    }

    const Gusheh* g = gushehId_.isEmpty() ? nullptr : findGusheh(gushehId_.toStdString());
    currentTuning_ = g ? g->applyTo(*p) : p->buildTuning();

    const int shahedDeg = (g && g->shahedDegree > 0) ? g->shahedDegree : p->roles.shahedDegree;
    const int istDeg = (g && g->istDegree > 0) ? g->istDegree : p->roles.istDegree;

    santurModel_.rebuild(currentTuning_, p, shahedDeg, istDeg,
                         currentLang(), currentScheme(),
                         settings_->a4Hz(), settings_->koronCents());
    if (recordPrevious) {
        santurModel_.clearStatuses();
    }

    audioInput_.updateTuning(currentTuning_);
    audioInput_.updateA4(settings_->a4Hz());
    audioInput_.updateKoronCents(settings_->koronCents());

    if (!lockedPosId_.isEmpty()) {
        updateNoteDisplayForPos(lockedPosId_);
    } else if (!matchedPosId_.isEmpty()) {
        updateNoteDisplayForPos(matchedPosId_);
    }

    rebuildRetuneDiff();
    emit guidedChanged();
    emit readingChanged();
}

void TunerController::rebuildRetuneDiff() {
    retuneDiffList_.clear();
    if (!hasPreviousTuning_) {
        emit retuneDiffChanged();
        return;
    }
    const auto diffs = Tuning::diff(previousTuning_, currentTuning_);
    for (const auto& d : diffs) {
        Note fromN{d.letter, d.fromAcc, d.octave};
        Note toN{d.letter, d.toAcc, d.octave};
        const auto fromFmt = NoteNames::format(fromN, currentLang(), currentScheme(), false, true);
        const auto toFmt = NoteNames::format(toN, currentLang(), currentScheme(), false, true);
        const double fromF = fromN.freq(settings_->a4Hz(), settings_->koronCents());
        const double toF = toN.freq(settings_->a4Hz(), settings_->koronCents());
        const double deltaCents = 1200.0 * std::log2(toF / fromF);

        QVariantMap m;
        const QString pid = QString::fromStdString(d.positionId);
        m.insert(QStringLiteral("posId"), pid);
        m.insert(QStringLiteral("posLabel"), formatLocalizedPos(pid));
        m.insert(QStringLiteral("course"), d.course);
        m.insert(QStringLiteral("registerIndex"), static_cast<int>(d.reg));
        m.insert(QStringLiteral("fromBase"), QString::fromStdString(fromFmt.base));
        m.insert(QStringLiteral("fromAccKey"), QString::fromStdString(fromFmt.accidentalKey));
        m.insert(QStringLiteral("toBase"), QString::fromStdString(toFmt.base));
        m.insert(QStringLiteral("toAccKey"), QString::fromStdString(toFmt.accidentalKey));
        m.insert(QStringLiteral("deltaCents"), deltaCents);
        m.insert(QStringLiteral("direction"), deltaCents >= 0.0 ? 1 : -1);
        retuneDiffList_.append(m);
    }
    emit retuneDiffChanged();
}

void TunerController::updateNoteDisplayForPos(const QString& posId) {
    const Note n = currentTuning_.noteFor(posId.toStdString());
    const auto fmt = NoteNames::format(n, currentLang(), currentScheme(), false, false);
    noteBase_ = QString::fromStdString(fmt.base);
    noteAccKey_ = QString::fromStdString(fmt.accidentalKey);
    noteOctave_ = n.octave;
    targetHz_ = currentTuning_.targetFrequency(posId.toStdString(), settings_->a4Hz(), settings_->koronCents());
}

void TunerController::toggleLockPosition(const QString& posId) {
    if (activeMode_ == 1) return; // guided owns lock
    if (lockedPosId_ == posId) {
        clearLock();
        return;
    }
    lockedPosId_ = posId;
    santurModel_.setLockedPosition(lockedPosId_);
    audioInput_.updateLockedPosition(lockedPosId_);
    updateNoteDisplayForPos(lockedPosId_);
    emit lockedPosChanged();
    emit readingChanged();
}

void TunerController::clearLock() {
    if (activeMode_ == 1) return;
    if (lockedPosId_.isEmpty()) return;
    lockedPosId_.clear();
    santurModel_.setLockedPosition(QString());
    audioInput_.updateLockedPosition(QString());
    emit lockedPosChanged();
    emit readingChanged();
}

void TunerController::setActiveMode(int mode) {
    mode = std::clamp(mode, 0, 2);
    if (activeMode_ == mode) return;
    if (activeMode_ == 1) {
        saveCurrentGuidedProgressIfNeeded();
        santurModel_.clearStatuses();
        measuredMidHz_.fill(0.0);
    }
    activeMode_ = mode;
    settings_->setLastActiveMode(activeMode_);
    if (activeMode_ == 1) {
        syncCheckpointForCurrentMode();
    } else {
        lockedPosId_.clear();
        santurModel_.setLockedPosition(QString());
        audioInput_.updateLockedPosition(QString());
        guidedHoldActive_ = false;
        guidedInGrace_ = false;
        guidedInSilence_ = false;
        guidedHoldAccumMs_ = 0.0;
        guidedHoldProgress_ = 0.0;
        emit lockedPosChanged();
        emit guidedChanged();
    }
    emit activeModeChanged();
}

QString TunerController::posIdForGuidedStep(int step) const {
    if (step < 9) return QStringLiteral("L%1").arg(step + 1);
    if (step < 18) return QStringLiteral("M%1").arg(step - 8);
    return QStringLiteral("H%1").arg(step - 17);
}

QString TunerController::guidedPosId() const {
    return posIdForGuidedStep(guidedStep_);
}

QString TunerController::guidedPosLabel() const {
    return formatLocalizedPos(guidedPosId());
}

QString TunerController::guidedPhaseLabel() const {
    if (guidedStep_ < 9) return tr("Low row (yellow brass)");
    if (guidedStep_ < 18) return tr("Middle row (white steel)");
    return tr("High row — Bridge placement check");
}

QString TunerController::guidedNoteBase() const {
    const Note n = currentTuning_.noteFor(guidedPosId().toStdString());
    return QString::fromStdString(NoteNames::format(n, currentLang(), currentScheme(), false, false).base);
}

QString TunerController::guidedNoteAccKey() const {
    const Note n = currentTuning_.noteFor(guidedPosId().toStdString());
    return QString::fromStdString(NoteNames::accidentalKey(n.acc));
}

int TunerController::guidedNoteOctave() const {
    return currentTuning_.noteFor(guidedPosId().toStdString()).octave;
}

void TunerController::applyGuidedStepLock() {
    lockedPosId_ = guidedPosId();
    guidedHoldActive_ = false;
    guidedInGrace_ = false;
    guidedInSilence_ = false;
    guidedHoldAccumMs_ = 0.0;
    guidedHoldProgress_ = 0.0;
    bridgeAdviceCode_ = 0;
    bridgeOctaveErrorCents_ = 0.0;
    bridgeAdviceText_ = guidedIsBridgeCheck()
                            ? tr("Strike this high note to verify the bridge position.")
                            : QString();
    santurModel_.setLockedPosition(lockedPosId_);
    audioInput_.updateLockedPosition(lockedPosId_);
    updateNoteDisplayForPos(lockedPosId_);
    emit lockedPosChanged();
    emit guidedChanged();
    emit readingChanged();
}

void TunerController::guidedNext() {
    if (guidedStep_ < 26) {
        ++guidedStep_;
        const bool sameTuning = checkpoint_.valid &&
                                checkpoint_.presetId == presetId_ &&
                                checkpoint_.gushehId == gushehId_;
        if (!checkpoint_.valid || !sameTuning || guidedStep_ >= checkpoint_.step) {
            persistCheckpoint();
        }
    } else {
        persistCheckpoint();
        guidedStep_ = 0;
    }
    applyGuidedStepLock();
}

void TunerController::guidedPrev() {
    if (guidedStep_ > 0) {
        --guidedStep_;
    }
    applyGuidedStepLock();
}

void TunerController::guidedRestart() {
    guidedStep_ = 0;
    measuredMidHz_.fill(0.0);
    santurModel_.clearStatuses();
    clearGuidedCheckpoint();
    applyGuidedStepLock();
}

bool TunerController::hasGuidedCheckpoint() const {
    return checkpoint_.valid &&
           checkpoint_.presetId == presetId_ &&
           checkpoint_.gushehId == gushehId_;
}

void TunerController::saveCurrentGuidedProgressIfNeeded() {
    if (activeMode_ != 1 || presetId_.isEmpty()) return;
    const bool sameTuning = checkpoint_.valid &&
                            checkpoint_.presetId == presetId_ &&
                            checkpoint_.gushehId == gushehId_;
    const bool hasProgress = guidedStep_ > 0 || !santurModel_.exportStatuses().isEmpty();
    if (hasProgress && (!checkpoint_.valid || !sameTuning || guidedStep_ >= checkpoint_.step)) {
        persistCheckpoint();
    }
}

void TunerController::syncCheckpointForCurrentMode() {
    checkpoint_ = settings_->loadGuidedCheckpoint(presetId_, gushehId_);
    measuredMidHz_.fill(0.0);
    santurModel_.clearStatuses();
    if (activeMode_ == 1) {
        if (checkpoint_.valid) {
            guidedStep_ = std::clamp(checkpoint_.step, 0, 26);
            measuredMidHz_ = checkpoint_.midHz;
            santurModel_.restoreStatuses(checkpoint_.statuses, checkpoint_.cents);
            santurModel_.restoreBridges(checkpoint_.bridgeAdvice, checkpoint_.bridgeErr);
        } else {
            guidedStep_ = 0;
        }
        applyGuidedStepLock();
    } else {
        guidedStep_ = checkpoint_.valid ? std::clamp(checkpoint_.step, 0, 26) : 0;
        emit guidedChanged();
    }
}

void TunerController::persistCheckpoint() {
    checkpoint_.valid = true;
    checkpoint_.presetId = presetId_;
    checkpoint_.gushehId = gushehId_;
    checkpoint_.activeMode = activeMode_;
    checkpoint_.step = std::clamp(guidedStep_, 0, 26);
    checkpoint_.statuses = santurModel_.exportStatuses();
    checkpoint_.cents = santurModel_.exportCents();
    checkpoint_.midHz = measuredMidHz_;
    checkpoint_.bridgeAdvice = santurModel_.exportBridgeAdvice();
    checkpoint_.bridgeErr = santurModel_.exportBridgeErrors();
    settings_->setLastActiveMode(activeMode_);
    settings_->setLastPresetId(presetId_);
    settings_->setLastGushehId(gushehId_);
    settings_->saveGuidedCheckpoint(checkpoint_);
}

void TunerController::saveGuidedCheckpoint() {
    persistCheckpoint();
    emit guidedChanged();
}

void TunerController::resumeGuidedCheckpoint() {
    if (!hasGuidedCheckpoint()) return;

    guidedStep_ = std::clamp(checkpoint_.step, 0, 26);
    measuredMidHz_ = checkpoint_.midHz;
    santurModel_.restoreStatuses(checkpoint_.statuses, checkpoint_.cents);
    santurModel_.restoreBridges(checkpoint_.bridgeAdvice, checkpoint_.bridgeErr);

    if (activeMode_ != 1) {
        setActiveMode(1);
    } else {
        applyGuidedStepLock();
    }
}

void TunerController::clearGuidedCheckpoint() {
    settings_->clearGuidedCheckpoint(presetId_, gushehId_);
    checkpoint_ = GuidedCheckpoint{};
    emit guidedChanged();
}

QString TunerController::guidedCheckpointSummary() const {
    if (!hasGuidedCheckpoint()) return {};
    const QString pos = formatLocalizedPos(posIdForGuidedStep(checkpoint_.step));
    return QStringLiteral("%1 • %2 (%3/27)").arg(currentPresetTitle(), pos).arg(checkpoint_.step + 1);
}

bool TunerController::canResumeGuidedCheckpoint() const {
    return hasGuidedCheckpoint() && guidedStep_ != checkpoint_.step;
}

void TunerController::clearStatuses() {
    santurModel_.clearStatuses();
    measuredMidHz_.fill(0.0);
}

void TunerController::handleGuidedReading(const kook::Reading& r) {
    constexpr double kGuidedHoldMs = 850.0;
    constexpr double kSilenceKeepMs = 6000.0;
    constexpr double kMildOffGraceMs = 400.0;
    constexpr double kFarOffGraceMs = 180.0;

    auto resetHold = [&]() {
        guidedHoldActive_ = false;
        guidedInGrace_ = false;
        guidedInSilence_ = false;
        guidedHoldAccumMs_ = 0.0;
        if (guidedHoldProgress_ > 0.0) {
            guidedHoldProgress_ = 0.0;
            emit guidedChanged();
        }
    };

    auto pauseWithGrace = [&](double limitMs) {
        if (guidedHoldAccumMs_ <= 0.0) {
            resetHold();
            return;
        }
        guidedHoldActive_ = false;
        if (!guidedInGrace_) {
            guidedInGrace_ = true;
            guidedGraceTimer_.restart();
            return;
        }
        if (guidedGraceTimer_.elapsed() >= limitMs) {
            resetHold();
        }
    };

    auto accumulateHold = [&](bool isBridgeFinal) {
        guidedInSilence_ = false;
        if (!guidedHoldActive_) {
            guidedHoldActive_ = true;
            guidedInGrace_ = false;
            guidedStepClock_.restart();
        } else {
            const double dt = std::clamp(static_cast<double>(guidedStepClock_.restart()), 0.0, 120.0);
            guidedHoldAccumMs_ += dt;
        }
        guidedHoldProgress_ = std::clamp(guidedHoldAccumMs_ / kGuidedHoldMs, 0.0, 1.0);
        emit guidedChanged();
        if (guidedHoldProgress_ >= 1.0) {
            if (!isBridgeFinal || guidedStep_ < 26) {
                guidedNext();
            }
        }
    };

    // Summation hold: pause and preserve accumulated progress across note fade-out /
    // holding / inter-strike silence for up to 6 seconds so multiple strikes sum to 100%.
    if (!r.valid || r.holding) {
        if (guidedHoldAccumMs_ <= 0.0) {
            resetHold();
            return;
        }
        guidedHoldActive_ = false;
        guidedInGrace_ = false;
        if (!guidedInSilence_) {
            guidedInSilence_ = true;
            guidedSilenceTimer_.restart();
            return;
        }
        if (guidedSilenceTimer_.elapsed() >= kSilenceKeepMs) {
            resetHold();
        }
        return;
    }

    guidedInSilence_ = false;

    if (guidedStep_ >= 9 && guidedStep_ < 18) {
        const int course = guidedStep_ - 8;
        if (std::fabs(r.cents) <= 3.5) {
            measuredMidHz_[static_cast<size_t>(course)] = r.freq;
        }
    }

    if (guidedIsBridgeCheck()) {
        const int course = guidedStep_ - 17;
        double midHz = measuredMidHz_[static_cast<size_t>(course)];
        if (midHz < 10.0) {
            midHz = currentTuning_.targetFrequency("M" + std::to_string(course),
                                                   settings_->a4Hz(), settings_->koronCents());
        }
        const auto check = kook::TunerEngine::checkBridgePlacement(midHz, r.freq, 4.0);
        bridgeAdviceCode_ = static_cast<int>(check.advice);
        bridgeOctaveErrorCents_ = check.octaveErrorCents;
        bridgeAdviceText_ = settings_->isPersian()
                                ? QString::fromStdString(check.messageFa)
                                : QString::fromStdString(check.messageEn);
        if (check.advice == kook::BridgeAdvice::InPlace) {
            accumulateHold(true);
        } else {
            const double limit = (std::fabs(check.octaveErrorCents) > 15.0) ? kFarOffGraceMs : kMildOffGraceMs;
            pauseWithGrace(limit);
            emit guidedChanged();
        }
        return;
    }

    // Hysteresis: enter in-tune at <= 3.0 cents, stay in-tune while <= 3.5 cents
    const double absC = std::fabs(r.cents);
    const double thresh = (guidedHoldAccumMs_ > 0.0) ? 3.5 : 3.0;
    if (absC <= thresh) {
        accumulateHold(false);
    } else if (absC <= 12.0) {
        if (guidedHoldAccumMs_ <= 0.0) {
            resetHold();
            return;
        }
        guidedHoldActive_ = false;
        if (!guidedInGrace_) {
            guidedInGrace_ = true;
            guidedGraceTimer_.restart();
            return;
        }
        if (guidedGraceTimer_.elapsed() >= kMildOffGraceMs) {
            guidedHoldAccumMs_ = std::max(0.0, guidedHoldAccumMs_ - 55.0);
            if (guidedHoldAccumMs_ <= 0.0) {
                resetHold();
            } else {
                guidedHoldProgress_ = std::clamp(guidedHoldAccumMs_ / kGuidedHoldMs, 0.0, 1.0);
                emit guidedChanged();
            }
        }
    } else {
        pauseWithGrace(kFarOffGraceMs);
    }
}

void TunerController::onReadingReady(const kook::Reading& r) {
    rmsDb_ = r.rmsDb;

    if (spectrumItem_ && !r.spectrumDb.empty()) {
        spectrumItem_->updateSpectrum(r.spectrumDb, audioInput_.sampleRate());
        if (r.valid) {
            spectrumItem_->setTargetHz(r.targetFreq);
            spectrumItem_->setMeasuredHz(r.freq);
            spectrumItem_->setHasSignal(true);
        } else {
            spectrumItem_->setHasSignal(false);
        }
    }

    if (!r.valid) {
        hasSignal_ = false;
        isHolding_ = false;
        tuningState_ = 0;
        hasBeat_ = false;
        santurModel_.setActiveCandidates({});
        if (activeMode_ == 1) {
            handleGuidedReading(r);
        }
        emit readingChanged();
        return;
    }

    hasSignal_ = true;
    isHolding_ = r.holding;
    measuredHz_ = r.freq;
    targetHz_ = r.targetFreq;
    cents_ = r.cents;

    const double absC = std::fabs(r.cents);
    tuningState_ = (absC <= 3.0) ? 1 : (absC <= 10.0 ? 2 : 3);

    hasBeat_ = (r.beatHz >= 0.3 && r.beatDepth >= 0.08);
    beatHz_ = r.beatHz;
    beatSpreadCents_ = r.beatSpreadCents;

    QSet<QString> activeIds;
    QStringList labels;
    for (const auto& id : r.candidateIds) {
        const QString qid = QString::fromStdString(id);
        activeIds.insert(qid);
        labels << formatLocalizedPos(qid);
    }
    isAmbiguous_ = (r.candidateIds.size() > 1);
    matchedPosId_ = QString::fromStdString(r.matchedId);
    matchedPosLabel_ = labels.join(QStringLiteral(" / "));

    if (!matchedPosId_.isEmpty()) {
        updateNoteDisplayForPos(matchedPosId_);
    }

    santurModel_.setActiveCandidates(activeIds);
    if (!r.holding) {
        for (const auto& qid : activeIds) {
            santurModel_.updateStatus(qid, tuningState_, r.cents);
        }

        // Track middle-register frequencies and compute bridge placement advice in all modes
        if (!matchedPosId_.isEmpty()) {
            const QChar regChar = matchedPosId_.at(0);
            bool okNum = false;
            const int courseNum = matchedPosId_.mid(1).toInt(&okNum);
            if (okNum && courseNum >= 1 && courseNum <= 9) {
                if (regChar == QLatin1Char('M') && (!isAmbiguous_ || lockedPosId_ == matchedPosId_)) {
                    if (std::fabs(r.cents) <= 15.0 || measuredMidHz_[static_cast<size_t>(courseNum)] < 10.0) {
                        measuredMidHz_[static_cast<size_t>(courseNum)] = r.freq;
                    }
                } else if (regChar == QLatin1Char('H')) {
                    double midHz = measuredMidHz_[static_cast<size_t>(courseNum)];
                    if (midHz < 10.0) {
                        midHz = currentTuning_.targetFrequency("M" + std::to_string(courseNum),
                                                               settings_->a4Hz(), settings_->koronCents());
                    }
                    const auto check = kook::TunerEngine::checkBridgePlacement(midHz, r.freq, 4.0);
                    santurModel_.setBridgeStatus(courseNum,
                                                 static_cast<int>(check.advice),
                                                 check.octaveErrorCents);
                }
            }
        }
    }

    if (activeMode_ == 1) {
        handleGuidedReading(r);
    }

    emit readingChanged();
}

void TunerController::onSettingsChanged() {
    applyCurrentTuning(false);
    if (!lockedPosId_.isEmpty()) {
        emit lockedPosChanged();
    }
    emit presetListsChanged();
    emit guidedChanged();
    emit readingChanged();
}
