#ifndef REWRAITHED_LAUNCHER_QT_H
#define REWRAITHED_LAUNCHER_QT_H

#include <windows.h>

class QApplication;

extern "C" int wWinMain(HINSTANCE instance, HINSTANCE previous, PWSTR commandLine, int show); /* launcher.c */

/* Runs the Windows launcher's wWinMain on Qt until its window closes. */
void startLauncher(QApplication &app);

#endif
