#include "SanturModel.h"

#include "kook/theory/note.hpp"

#include <QSet>

using namespace kook::theory;

SanturModel::SanturModel(QObject* parent) : QAbstractListModel(parent) {}

int SanturModel::rowCount(const QModelIndex& parent) const {
    if (parent.isValid()) return 0;
    return items_.size();
}

QVariant SanturModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= items_.size()) return {};
    const Item& it = items_.at(index.row());
    switch (role) {
        case PosIdRole:         return it.posId;
        case RegisterIndexRole: return it.registerIndex;
        case CourseRole:        return it.course;
        case NoteBaseRole:      return it.noteBase;
        case AccKeyRole:        return it.accKey;
        case NotePlainRole:     return it.notePlain;
        case OctaveRole:        return it.octave;
        case TargetFreqRole:    return it.targetFreq;
        case StatusRole:        return it.status;
        case LastCentsRole:     return it.lastCents;
        case IsActiveRole:      return it.isActive;
        case IsLockedRole:      return it.isLocked;
        case RoleTagRole:       return it.roleTag;
        default:                return {};
    }
}

QHash<int, QByteArray> SanturModel::roleNames() const {
    return {
        {PosIdRole, "posId"},
        {RegisterIndexRole, "registerIndex"},
        {CourseRole, "course"},
        {NoteBaseRole, "noteBase"},
        {AccKeyRole, "accKey"},
        {NotePlainRole, "notePlain"},
        {OctaveRole, "octave"},
        {TargetFreqRole, "targetFreq"},
        {StatusRole, "status"},
        {LastCentsRole, "lastCents"},
        {IsActiveRole, "isActive"},
        {IsLockedRole, "isLocked"},
        {RoleTagRole, "roleTag"}
    };
}

void SanturModel::rebuild(const Tuning& tuning,
                          const Preset* preset,
                          int shahedDegree,
                          int istDegree,
                          Lang lang,
                          NoteScheme scheme,
                          double a4Hz,
                          double koronCents) {
    // Preserve tuning status and lock across language/scheme refreshes
    QHash<QString, int> prevStatus;
    QHash<QString, double> prevCents;
    QSet<QString> prevActive;
    QString prevLocked;
    for (const auto& it : items_) {
        prevStatus.insert(it.posId, it.status);
        prevCents.insert(it.posId, it.lastCents);
        if (it.isActive) prevActive.insert(it.posId);
        if (it.isLocked) prevLocked = it.posId;
    }

    QSet<int> shahedLetters;
    QSet<int> istLetters;
    QSet<int> moteghayerLetters;
    if (preset && preset->family != PresetFamily::Western) {
        if (shahedDegree >= 1 && shahedDegree <= 7) {
            shahedLetters.insert(static_cast<int>(nextLetter(preset->tonicLetter, shahedDegree - 1)));
        }
        if (istDegree >= 1 && istDegree <= 7) {
            istLetters.insert(static_cast<int>(nextLetter(preset->tonicLetter, istDegree - 1)));
        }
        for (int deg : preset->roles.moteghayerDegrees) {
            if (deg >= 1 && deg <= 7) {
                moteghayerLetters.insert(static_cast<int>(nextLetter(preset->tonicLetter, deg - 1)));
            }
        }
    }

    beginResetModel();
    items_.clear();
    bridgeStatus_.fill(0);
    bridgeErrorCents_.fill(0.0);
    const auto& positions = tuning.layout().positions();
    items_.reserve(static_cast<int>(positions.size()));

    for (const auto& p : positions) {
        Item it;
        it.posId = QString::fromStdString(p.id);
        it.registerIndex = static_cast<int>(p.reg);
        it.course = p.course;
        const Note n = tuning.noteFor(p.id);
        const auto fmt = NoteNames::format(n, lang, scheme, false, false);
        it.noteBase = QString::fromStdString(fmt.base);
        it.accKey = QString::fromStdString(fmt.accidentalKey);
        it.notePlain = QString::fromStdString(fmt.plainText());
        it.octave = n.octave;
        it.targetFreq = tuning.targetFrequency(p.id, a4Hz, koronCents);
        it.status = prevStatus.value(it.posId, 0);
        it.lastCents = prevCents.value(it.posId, 0.0);
        it.isActive = prevActive.contains(it.posId);
        it.isLocked = (it.posId == prevLocked);

        const int lIdx = static_cast<int>(p.letter);
        if (shahedLetters.contains(lIdx)) {
            it.roleTag = QStringLiteral("shahed");
        } else if (istLetters.contains(lIdx)) {
            it.roleTag = QStringLiteral("ist");
        } else if (moteghayerLetters.contains(lIdx)) {
            it.roleTag = QStringLiteral("moteghayer");
        }
        items_.append(std::move(it));
    }
    endResetModel();
    emit bridgeStatusChanged();
}

void SanturModel::updateStatus(const QString& posId, int status, double cents) {
    for (int i = 0; i < items_.size(); ++i) {
        if (items_[i].posId == posId) {
            if (items_[i].status != status || qAbs(items_[i].lastCents - cents) > 0.1) {
                items_[i].status = status;
                items_[i].lastCents = cents;
                const QModelIndex idx = index(i);
                emit dataChanged(idx, idx, {StatusRole, LastCentsRole});
            }
            return;
        }
    }
}

void SanturModel::clearStatuses() {
    for (int i = 0; i < items_.size(); ++i) {
        items_[i].status = 0;
        items_[i].lastCents = 0.0;
    }
    if (!items_.isEmpty()) {
        emit dataChanged(index(0), index(items_.size() - 1), {StatusRole, LastCentsRole});
    }
    bridgeStatus_.fill(0);
    bridgeErrorCents_.fill(0.0);
    emit bridgeStatusChanged();
}

void SanturModel::setBridgeStatus(int course, int adviceCode, double errorCents) {
    if (course < 1 || course > 9) return;
    const auto idx = static_cast<size_t>(course);
    if (bridgeStatus_[idx] != adviceCode || qAbs(bridgeErrorCents_[idx] - errorCents) > 0.1) {
        bridgeStatus_[idx] = adviceCode;
        bridgeErrorCents_[idx] = errorCents;
        emit bridgeStatusChanged();
    }
}

int SanturModel::bridgeAdviceForCourse(int course) const {
    if (course < 1 || course > 9) return 0;
    return bridgeStatus_[static_cast<size_t>(course)];
}

double SanturModel::bridgeErrorForCourse(int course) const {
    if (course < 1 || course > 9) return 0.0;
    return bridgeErrorCents_[static_cast<size_t>(course)];
}

QVariantMap SanturModel::exportStatuses() const {
    QVariantMap out;
    for (const auto& it : items_) {
        if (it.status > 0) {
            out.insert(it.posId, it.status);
        }
    }
    return out;
}

QVariantMap SanturModel::exportCents() const {
    QVariantMap out;
    for (const auto& it : items_) {
        if (it.status > 0) {
            out.insert(it.posId, it.lastCents);
        }
    }
    return out;
}

void SanturModel::restoreStatuses(const QVariantMap& statuses, const QVariantMap& cents) {
    for (int i = 0; i < items_.size(); ++i) {
        const QString& id = items_[i].posId;
        items_[i].status = statuses.value(id, 0).toInt();
        items_[i].lastCents = cents.value(id, 0.0).toDouble();
    }
    if (!items_.isEmpty()) {
        emit dataChanged(index(0), index(items_.size() - 1), {StatusRole, LastCentsRole});
    }
}

void SanturModel::restoreBridges(const std::array<int, 10>& advice, const std::array<double, 10>& err) {
    bridgeStatus_ = advice;
    bridgeErrorCents_ = err;
    emit bridgeStatusChanged();
}

void SanturModel::setActiveCandidates(const QSet<QString>& ids) {
    for (int i = 0; i < items_.size(); ++i) {
        const bool active = ids.contains(items_[i].posId);
        if (items_[i].isActive != active) {
            items_[i].isActive = active;
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {IsActiveRole});
        }
    }
}

void SanturModel::setLockedPosition(const QString& posId) {
    for (int i = 0; i < items_.size(); ++i) {
        const bool locked = (!posId.isEmpty() && items_[i].posId == posId);
        if (items_[i].isLocked != locked) {
            items_[i].isLocked = locked;
            const QModelIndex idx = index(i);
            emit dataChanged(idx, idx, {IsLockedRole});
        }
    }
}

QString SanturModel::notePlainFor(const QString& posId) const {
    for (const auto& it : items_) {
        if (it.posId == posId) return it.notePlain;
    }
    return {};
}

double SanturModel::targetFreqFor(const QString& posId) const {
    for (const auto& it : items_) {
        if (it.posId == posId) return it.targetFreq;
    }
    return 0.0;
}
