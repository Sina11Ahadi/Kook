#include "AppSettings.h"
#include "LanguageManager.h"
#include "SpectrumItem.h"
#include "ToneGenerator.h"
#include "TunerController.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>

int main(int argc, char* argv[]) {
    qputenv("QT_QUICK_CONTROLS_MATERIAL_THEME", "Dark");
    qputenv("QT_QUICK_CONTROLS_MATERIAL_ACCENT", "#D4A359");
    qputenv("QT_QUICK_CONTROLS_MATERIAL_PRIMARY", "#1C1E26");

    QQuickStyle::setStyle(QStringLiteral("Material"));

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Kook"));
    app.setOrganizationName(QStringLiteral("Kook"));
    app.setApplicationDisplayName(QStringLiteral("Kook — Santur Tuner"));
    app.setWindowIcon(QIcon(QStringLiteral(":/qt/qml/Kook/assets/icon/kook.svg")));

    AppSettings settings;
    const int regFontId = QFontDatabase::addApplicationFont(
        QStringLiteral(":/qt/qml/Kook/assets/fonts/Vazirmatn-Regular.ttf"));
    QFontDatabase::addApplicationFont(
        QStringLiteral(":/qt/qml/Kook/assets/fonts/Vazirmatn-SemiBold.ttf"));
    if (regFontId >= 0) {
        const auto families = QFontDatabase::applicationFontFamilies(regFontId);
        if (!families.isEmpty()) {
            settings.setBundledFontFamily(families.first());
        }
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));

    LanguageManager langManager(&engine);
    langManager.applyLanguage(settings.language());
    QObject::connect(&settings, &AppSettings::languageChanged, &langManager, [&]() {
        langManager.applyLanguage(settings.language());
    });

    ToneGenerator toneGenerator;
    TunerController tunerController(&settings);

    qmlRegisterSingletonInstance("Kook.Backend", 1, 0, "AppSettings", &settings);
    qmlRegisterSingletonInstance("Kook.Backend", 1, 0, "LanguageManager", &langManager);
    qmlRegisterSingletonInstance("Kook.Backend", 1, 0, "ToneGenerator", &toneGenerator);
    qmlRegisterSingletonInstance("Kook.Backend", 1, 0, "TunerController", &tunerController);
    qmlRegisterType<SpectrumItem>("Kook.Backend", 1, 0, "SpectrumItem");

    const QUrl url(QStringLiteral("qrc:/qt/qml/Kook/qml/Main.qml"));
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject* obj, const QUrl& objUrl) {
            if (!obj && url == objUrl) {
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);

    engine.load(url);
    tunerController.startAudio();

    return app.exec();
}
