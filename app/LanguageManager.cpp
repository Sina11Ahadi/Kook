#include "LanguageManager.h"

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlEngine>

LanguageManager::LanguageManager(QQmlEngine* engine, QObject* parent)
    : QObject(parent), engine_(engine) {}

void LanguageManager::applyLanguage(const QString& code) {
    const QString lang = (code == QStringLiteral("fa")) ? QStringLiteral("fa") : QStringLiteral("en");

    if (installed_) {
        QCoreApplication::removeTranslator(&translator_);
        installed_ = false;
    }

    if (lang == QStringLiteral("fa")) {
        if (translator_.load(QStringLiteral(":/i18n/kook_fa.qm"))) {
            QCoreApplication::installTranslator(&translator_);
            installed_ = true;
        }
        QGuiApplication::setLayoutDirection(Qt::RightToLeft);
    } else {
        if (translator_.load(QStringLiteral(":/i18n/kook_en.qm"))) {
            QCoreApplication::installTranslator(&translator_);
            installed_ = true;
        }
        QGuiApplication::setLayoutDirection(Qt::LeftToRight);
    }

    currentLang_ = lang;
    if (engine_) {
        engine_->retranslate();
    }
    emit languageChanged();
}
