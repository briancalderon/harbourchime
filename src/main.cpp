#ifdef QT_QML_DEBUG
#include <QtQuick>
#endif

#include <sailfishapp.h>

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlContext>
#include <QQuickView>
#include <QScopedPointer>
#include <QStringList>

#include "chimeengine.h"
#include "chimescheduler.h"
#include "chimesettings.h"

static bool hasArg(int argc, char *argv[], const char *flag)
{
    for (int i = 1; i < argc; ++i) {
        if (qstrcmp(argv[i], flag) == 0) {
            return true;
        }
    }
    return false;
}

int main(int argc, char *argv[])
{
    const bool triggerMode = hasArg(argc, argv, "--trigger");
    const bool testMode = hasArg(argc, argv, "--test");
    const bool forceMode = hasArg(argc, argv, "--force");

    // Headless background worker mode invoked by harbour-chime.service / timer
    if (triggerMode || testMode) {
        QCoreApplication app(argc, argv);
        app.setOrganizationName(QStringLiteral("harbour-chime"));
        app.setApplicationName(QStringLiteral("harbour-chime"));

        ChimeSettings settings;
        if (triggerMode && !forceMode) {
            if (!settings.enabled()) {
                return 0;
            }
            if (!settings.claimMinuteSlot()) {
                return 0;
            }
        }

        ChimeEngine engine(&settings);
        QObject::connect(&engine, &ChimeEngine::headlessFinished, &app, &QCoreApplication::quit);
        engine.runHeadlessChime(testMode);
        return app.exec();
    }

    // Native Sailfish Silica GUI mode
    QScopedPointer<QGuiApplication> app(SailfishApp::application(argc, argv));
    app->setOrganizationName(QStringLiteral("harbour-chime"));
    app->setApplicationName(QStringLiteral("harbour-chime"));

    ChimeSettings settings;
    ChimeScheduler scheduler(&settings);
    ChimeEngine engine(&settings);

    // Ensure the systemd user timer matches persisted settings on launch
    scheduler.syncSchedule();

    QScopedPointer<QQuickView> view(SailfishApp::createView());
    QQmlContext *ctx = view->rootContext();
    ctx->setContextProperty(QStringLiteral("chimeSettings"), &settings);
    ctx->setContextProperty(QStringLiteral("chimeScheduler"), &scheduler);
    ctx->setContextProperty(QStringLiteral("chimeEngine"), &engine);

    view->setSource(SailfishApp::pathToMainQml());
    view->show();

    return app->exec();
}
