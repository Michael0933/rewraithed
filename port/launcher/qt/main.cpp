#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QTextStream>

int main(int argc, char **argv)
{
    for (int i = 1; i < argc; ++i)
    {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--version"))
        {
            QTextStream(stdout) << "Rewraithed " << REWRAITHED_VERSION << Qt::endl;
            return 0;
        }
    }
    QApplication app(argc, argv);
    app.setDesktopFileName(QStringLiteral("rewraithed-launcher"));
    app.setWindowIcon(QIcon(QStringLiteral(":/rewraithed-launcher.ico")));
    app.setApplicationName(QStringLiteral("Rewraithed"));
    app.setApplicationVersion(QStringLiteral(REWRAITHED_VERSION));
    const QString directory = QCoreApplication::applicationDirPath();
    MainWindow window(directory, QDir(directory).filePath(QStringLiteral("rewraithed.ini")));
    window.show();
    return app.exec();
}
