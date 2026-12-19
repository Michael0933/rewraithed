#include "launcher_qt.h"

#include <QtWidgets>

#include <cstdio>
#include <cstring>

/* The games are 32-bit and use the system's own 32-bit libraries: names the missing ones
 * and the command that installs them. */
static void checkGameLibraries()
{
    QProcess ldconfig;
    ldconfig.start("/sbin/ldconfig", {"-p"});
    if (!ldconfig.waitForFinished() || ldconfig.exitCode() != 0)
    {
        return;
    }
    const QString libraries = ldconfig.readAllStandardOutput();
    QStringList missing;
    for (const char *name : {"libGL.so.1", "libpipewire-0.3.so.0", "libcurl.so.4"})
    {
        if (!libraries.contains(QString("\t%1 (libc6)").arg(name)))
        {
            missing << name;
        }
    }
    if (missing.isEmpty())
    {
        return;
    }
    QString message = "The games need 32-bit libraries that this system does not have: " + missing.join(", ") + ".";
    const bool pacman = !QStandardPaths::findExecutable("pacman").isEmpty();
    if (pacman || !QStandardPaths::findExecutable("apt").isEmpty())
    {
        message += "\n\nTo install them, run this in a terminal:\n\n";
        message += pacman ? "sudo pacman -S --needed lib32-mesa lib32-libglvnd lib32-pipewire lib32-curl"
                          : "sudo dpkg --add-architecture i386 && sudo apt update && sudo apt install libgl1:i386 "
                            "libgl1-mesa-dri:i386 libpipewire-0.3-0t64:i386 libcurl4t64:i386";
        message += "\n\nWith NVIDIA's own driver, install its 32-bit package instead of Mesa's.";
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
    checkGameLibraries();
    startLauncher(app);
    return 0;
}
