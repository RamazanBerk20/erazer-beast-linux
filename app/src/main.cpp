#include "cli.h"
#include "controller.h"
#include "icons.h"

#include <QApplication>
#include <QLocalServer>
#include <QLocalSocket>
#include <QPalette>
#include <QStyleFactory>
#include <unistd.h>

int main(int argc, char *argv[])
{
    if (Cli::wanted(argc, argv)) return Cli::run(argc, argv);   // `erazer ripple 80`: no GUI

    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("erazer-control"));
    QApplication::setOrganizationName(QStringLiteral("erazer-control"));
    QApplication::setApplicationDisplayName(QStringLiteral("Erazer Control"));
    QApplication::setApplicationVersion(QStringLiteral(APP_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("erazer-control"));
    QApplication::setQuitOnLastWindowClosed(false);

    // Single instance: a second launch just brings the window up.
    const QString key = QStringLiteral("erazer-control-%1").arg(getuid());
    {
        QLocalSocket probe;
        probe.connectToServer(key);
        if (probe.waitForConnected(300)) {
            // Forward a command to the running instance: --hide, --page N, or just show.
            const QStringList args = QApplication::arguments();
            QByteArray cmd = "show\n";
            if (args.contains(QStringLiteral("--hide"))) cmd = "hide\n";
            else if (const int i = args.indexOf(QStringLiteral("--page")); i > 0 && i + 1 < args.size())
                cmd = "page " + args[i + 1].toLatin1() + "\n";
            probe.write(cmd);
            probe.waitForBytesWritten(300);
            return 0;
        }
    }
    QLocalServer::removeServer(key);
    QLocalServer server;
    server.listen(key);

    // Fusion is compiled into Qt: no style plugin to load, and it follows the dark palette.
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette pal;
    pal.setColor(QPalette::Window, QColor(11, 11, 13));
    pal.setColor(QPalette::WindowText, QColor(220, 220, 224));
    pal.setColor(QPalette::Base, QColor(24, 24, 28));
    pal.setColor(QPalette::AlternateBase, QColor(30, 30, 34));
    pal.setColor(QPalette::Text, QColor(220, 220, 224));
    pal.setColor(QPalette::Button, QColor(28, 28, 32));
    pal.setColor(QPalette::ButtonText, QColor(220, 220, 224));
    pal.setColor(QPalette::Highlight, QColor(30, 167, 255));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    pal.setColor(QPalette::ToolTipBase, QColor(28, 28, 32));
    pal.setColor(QPalette::ToolTipText, QColor(220, 220, 224));
    pal.setColor(QPalette::Link, QColor(30, 167, 255));
    QApplication::setPalette(pal);
    QApplication::setWindowIcon(Icons::appIcon());

    const bool minimized = QApplication::arguments().contains(QStringLiteral("--minimized"));
    Controller ctl(minimized);

    QObject::connect(&server, &QLocalServer::newConnection, &ctl, [&] {
        while (QLocalSocket *s = server.nextPendingConnection()) {
            QObject::connect(s, &QLocalSocket::readyRead, s, [s, &ctl] {
                const QByteArray cmd = s->readAll().trimmed();
                if (cmd == "show") ctl.showWindow();
                else if (cmd == "hide") ctl.hideWindow();
                else if (cmd == "reload") ctl.reload();
                else if (cmd.startsWith("page ")) ctl.showPage(cmd.mid(5).toInt());
                s->disconnectFromServer();
            });
            QObject::connect(s, &QLocalSocket::disconnected, s, &QObject::deleteLater);
        }
    });
    return app.exec();
}
