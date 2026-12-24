#pragma once

#include "kook/theory/note_names.hpp"
#include "kook/theory/presets.hpp"
#include "kook/theory/tuning.hpp"

#include <QAbstractListModel>
#include <QSet>
#include <QString>
#include <QVariantMap>
#include <QVector>

#include <array>

class SanturModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum Roles {
        PosIdRole = Qt::UserRole + 1,
        RegisterIndexRole,
        CourseRole,
        NoteBaseRole,
        AccKeyRole,
        NotePlainRole,
        OctaveRole,
        TargetFreqRole,
        StatusRole,
        LastCentsRole,
        IsActiveRole,
        IsLockedRole,
        RoleTagRole
    };
    Q_ENUM(Roles)

    struct Item {
        QString posId;
        int registerIndex = 0; // 0=Low, 1=Mid, 2=High
        int course = 1;        // 1..9
        QString noteBase;
        QString accKey;
        QString notePlain;
        int octave = 3;
        double targetFreq = 0.0;
        int status = 0;        // 0=untested, 1=inTune, 2=near, 3=off
        double lastCents = 0.0;
        bool isActive = false;
        bool isLocked = false;
        QString roleTag;       // "", "ist", "shahed", "moteghayer"
    };

    explicit SanturModel(QObject* parent = nullptr);

    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    void rebuild(const kook::theory::Tuning& tuning,
                 const kook::theory::Preset* preset,
                 int shahedDegree,
                 int istDegree,
                 kook::theory::Lang lang,
                 kook::theory::NoteScheme scheme,
                 double a4Hz,
                 double koronCents);

    void updateStatus(const QString& posId, int status, double cents);
    void clearStatuses();
    void setActiveCandidates(const QSet<QString>& ids);
    void setLockedPosition(const QString& posId);
    void setBridgeStatus(int course, int adviceCode, double errorCents);
    QVariantMap exportStatuses() const;
    QVariantMap exportCents() const;
    void restoreStatuses(const QVariantMap& statuses, const QVariantMap& cents);
    void restoreBridges(const std::array<int, 10>& advice, const std::array<double, 10>& err);
    std::array<int, 10> exportBridgeAdvice() const { return bridgeStatus_; }
    std::array<double, 10> exportBridgeErrors() const { return bridgeErrorCents_; }
    Q_INVOKABLE int bridgeAdviceForCourse(int course) const;
    Q_INVOKABLE double bridgeErrorForCourse(int course) const;
    QString notePlainFor(const QString& posId) const;
    double targetFreqFor(const QString& posId) const;

signals:
    void bridgeStatusChanged();

private:
    QVector<Item> items_;
    std::array<int, 10> bridgeStatus_{};
    std::array<double, 10> bridgeErrorCents_{};
};
