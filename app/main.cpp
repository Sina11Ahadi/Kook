#include "AppSettings.h"
#include "LanguageManager.h"
#include "SpectrumItem.h"
#include "ToneGenerator.h"
#include "TunerController.h"

#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTimer>
#include <QUrl>

#ifdef Q_OS_ANDROID
#include <QJniObject>
#endif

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

    QString screenshotPath;
    int initialMode = -1;
    int winW = 0;
    int winH = 0;
    bool autoStart = false;
    const QStringList args = app.arguments();
    for (int i = 1; i < args.size(); ++i) {
        if (args[i] == QStringLiteral("--screenshot") && i + 1 < args.size()) {
            screenshotPath = args[++i];
        } else if (args[i] == QStringLiteral("--mode") && i + 1 < args.size()) {
            bool ok = false;
            const int m = args[++i].toInt(&ok);
            if (ok && m >= 0 && m <= 2) initialMode = m;
        } else if (args[i] == QStringLiteral("--size") && i + 1 < args.size()) {
            const QStringList dims = args[++i].split(QLatin1Char('x'));
            if (dims.size() == 2) {
                winW = dims[0].toInt();
                winH = dims[1].toInt();
            }
        } else if (args[i] == QStringLiteral("--auto-start")) {
            autoStart = true;
        }
    }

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
    if (initialMode >= 0) {
        tunerController.setActiveMode(initialMode);
    }

    if (winW > 0 && winH > 0) {
        for (QObject* obj : engine.rootObjects()) {
            if (auto* win = qobject_cast<QQuickWindow*>(obj)) {
                win->resize(winW, winH);
                break;
            }
        }
    }

#ifdef Q_OS_ANDROID
    // Keep the screen awake while tuning a santur on Android.
    QNativeInterface::QAndroidApplication::runOnAndroidMainThread([]() {
        QJniObject activity = QNativeInterface::QAndroidApplication::context();
        if (activity.isValid()) {
            QJniObject window = activity.callObjectMethod("getWindow", "()Landroid/view/Window;");
            if (window.isValid()) {
                constexpr jint FLAG_KEEP_SCREEN_ON = 128;
                window.callMethod<void>("addFlags", "(I)V", FLAG_KEEP_SCREEN_ON);
            }
        }
    });
#endif

    if (autoStart) {
        tunerController.startAudio();
    }

    if (!screenshotPath.isEmpty()) {
        QTimer::singleShot(450, &app, [&engine, &app, screenshotPath]() {
            const auto roots = engine.rootObjects();
            for (QObject* obj : roots) {
                if (auto* win = qobject_cast<QQuickWindow*>(obj)) {
                    const QImage img = win->grabWindow();
                    img.save(screenshotPath);
                    break;
                }
            }
            app.quit();
        });
    }

    return app.exec();
}
