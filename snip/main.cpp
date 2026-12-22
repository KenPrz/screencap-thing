// SPDX-License-Identifier: GPL-3.0-or-later
#include "snipper.h"

#include <QApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <cstdio>

namespace {
// Tell the background process to start a snip. D-Bus launches it if needed.
int requestSnip(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    const auto reply = QDBusConnection::sessionBus().call(
      QDBusMessage::createMethodCall(serviceName, "/", serviceName, "snip"));
    if (reply.type() == QDBusMessage::ErrorMessage) {
        std::fprintf(
          stderr, "screencap-thing: %s\n", qPrintable(reply.errorMessage()));
        return 1;
    }
    return 0;
}

int runDaemon(int argc, char** argv)
{
    // One Qt pixel is one screen pixel; the UI scales itself (see uiScale).
    qputenv("QT_ENABLE_HIGHDPI_SCALING", "0");
    QApplication app(argc, argv);
    if (QGuiApplication::platformName() != QLatin1String("xcb")) {
        std::fprintf(stderr, "screencap-thing: only X11 sessions are supported\n");
        return 1;
    }
    QApplication::setQuitOnLastWindowClosed(false);

    Snipper snipper;
    auto bus = QDBusConnection::sessionBus();
    // Object first: a waiting caller is served as soon as the name appears.
    if (!bus.registerObject("/", &snipper, QDBusConnection::ExportScriptableSlots)) {
        std::fprintf(stderr, "screencap-thing: no D-Bus session\n");
        return 1;
    }
    if (!bus.registerService(serviceName)) {
        return 0; // already running
    }
    return app.exec();
}
}

int main(int argc, char** argv)
{
    QCoreApplication::setApplicationName(QStringLiteral("screencap-thing"));
    QCoreApplication::setApplicationVersion(QStringLiteral("0.1.0"));
    if (argc == 1) {
        return requestSnip(argc, argv);
    }
    if (argc == 2 && qstrcmp(argv[1], "--daemon") == 0) {
        return runDaemon(argc, argv);
    }
    std::puts("Usage: screencap-thing            snip an area of the screen\n"
              "       screencap-thing --daemon   run in the background");
    return argc == 2 && qstrcmp(argv[1], "--help") == 0 ? 0 : 2;
}
