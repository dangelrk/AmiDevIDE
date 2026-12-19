#include "app/MainWindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("AmigaIDE"));
    QApplication::setApplicationName(QStringLiteral("AmigaIDE"));
    // macOS takes it from the bundle; setting it here would replace that one
#ifndef Q_OS_MACOS
    QIcon icon;
    for (int s : {16, 24, 32, 48, 64, 128, 256})
        icon.addFile(QStringLiteral(":/icons/%1.png").arg(s), QSize(s, s));
    QApplication::setWindowIcon(icon);
    QGuiApplication::setDesktopFileName(QStringLiteral("amigaide"));   // Linux: amigaide.desktop
#endif

    MainWindow window;
    window.show();

    return QApplication::exec();
}
