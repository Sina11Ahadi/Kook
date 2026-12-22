#pragma once

#include <QObject>
#include <QString>
#include <QTranslator>

class QQmlEngine;

class LanguageManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString currentLanguage READ currentLanguage NOTIFY languageChanged)

public:
    explicit LanguageManager(QQmlEngine* engine, QObject* parent = nullptr);

    QString currentLanguage() const { return currentLang_; }
    Q_INVOKABLE void applyLanguage(const QString& code);

signals:
    void languageChanged();

private:
    QQmlEngine* engine_ = nullptr;
    QTranslator translator_;
    bool installed_ = false;
    QString currentLang_;
};
