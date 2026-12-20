#include "launcher_qt.h"

#include <QtWidgets>

#include <cstdio>
#include <cstring>

/* The games are 32-bit and use the system's own graphics driver: without its 32-bit
 * libraries, shows the command that installs them. */
static void checkGraphicsDriver()
{
    QProcess ldconfig;
    ldconfig.start("/sbin/ldconfig", {"-p"});
    if (!ldconfig.waitForFinished() || ldconfig.exitCode() != 0)
    {
        return;
    }
    if (ldconfig.readAllStandardOutput().contains("\tlibGL.so.1 (libc6)"))
    {
        return;
    }
    QString message = "The games need the 32-bit graphics driver, which this system does not have.";
    const bool pacman = !QStandardPaths::findExecutable("pacman").isEmpty();
    if (pacman || !QStandardPaths::findExecutable("apt").isEmpty())
    {
        message += "\n\nTo install it, run this in a terminal:\n\n";
        message += pacman ? "sudo pacman -S --needed lib32-mesa lib32-libglvnd"
                          : "sudo dpkg --add-architecture i386 && sudo apt update && sudo apt install libgl1:i386 "
                            "libgl1-mesa-dri:i386";
        message += QString("\n\nWith NVIDIA's own driver, replace %1 with its 32-bit package.")
                       .arg(pacman ? "lib32-mesa" : "libgl1-mesa-dri:i386");
    }
    QMessageBox box(QMessageBox::Warning, "Rewraithed", message);
    box.setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
    box.exec();
}

int main(int argc, char **argv)
{
    for (int i = 1; i < argc; i++)
    {
        if (!strcmp(argv[i], "--version"))
        {
            printf("Rewraithed %ls\n", REWRAITHED_VERSION);
            return 0;
        }
    }
    QApplication app(argc, argv);
    /* the AppImage has its own bsdtar, which unpacks prototype archives */
    qputenv("PATH", QFile::encodeName(QCoreApplication::applicationDirPath()) + ':' + qgetenv("PATH"));
    checkGraphicsDriver();
    startLauncher(app);
    return 0;
}
