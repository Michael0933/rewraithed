#include "launcher_qt.h"

#include <QApplication>

#include <cstdio>
#include <cstring>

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
    startLauncher(app);
    return 0;
}
