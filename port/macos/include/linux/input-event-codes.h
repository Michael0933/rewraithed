/* Replaces Linux's header for port/linux/launcher/win32_qt.cpp. That file reads Linux's key code
 * from Qt's scan code. On macOS, Qt gives only the Mac's key code, as the virtual key.
 * The values here are not Linux's. */
#ifndef REWRAITHED_MACOS_KEYS_H
#define REWRAITHED_MACOS_KEYS_H

#include <QKeyEvent>

/* The launcher counts through 1 to 9, F1 to F10 and each row of letters: leave no gaps. */
enum
{
    KEY_NONE,
    KEY_1, KEY_2, KEY_3, KEY_4, KEY_5, KEY_6, KEY_7, KEY_8, KEY_9, KEY_0,
    KEY_Q, KEY_W, KEY_E, KEY_R, KEY_T, KEY_Y, KEY_U, KEY_I, KEY_O, KEY_P,
    KEY_A, KEY_S, KEY_D, KEY_F, KEY_G, KEY_H, KEY_J, KEY_K, KEY_L,
    KEY_Z, KEY_X, KEY_C, KEY_V, KEY_B, KEY_N, KEY_M,
    KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7, KEY_F8, KEY_F9, KEY_F10, KEY_F11, KEY_F12,
    KEY_KP0, KEY_KP1, KEY_KP2, KEY_KP3, KEY_KP4, KEY_KP5, KEY_KP6, KEY_KP7, KEY_KP8, KEY_KP9,
    KEY_KPASTERISK, KEY_KPPLUS, KEY_KPMINUS, KEY_KPDOT, KEY_KPSLASH, KEY_KPENTER,
    KEY_BACKSPACE, KEY_TAB, KEY_ENTER, KEY_ESC, KEY_SPACE, KEY_CAPSLOCK,
    KEY_LEFTSHIFT, KEY_RIGHTSHIFT, KEY_LEFTCTRL, KEY_RIGHTCTRL, KEY_LEFTALT, KEY_RIGHTALT,
    KEY_PAGEUP, KEY_PAGEDOWN, KEY_END, KEY_HOME, KEY_LEFT, KEY_UP, KEY_RIGHT, KEY_DOWN, KEY_INSERT, KEY_DELETE,
    KEY_SEMICOLON, KEY_EQUAL, KEY_COMMA, KEY_MINUS, KEY_DOT, KEY_SLASH, KEY_GRAVE, KEY_LEFTBRACE, KEY_BACKSLASH,
    KEY_RIGHTBRACE, KEY_APOSTROPHE
};

struct MacKeyEvent : QKeyEvent
{
    quint32 nativeScanCode() const
    {
        /* index: the Mac's key code (kVK_ANSI_A = 0, HIToolbox/Events.h) */
        static const unsigned char keys[128] = {
            /* 0x00 */ KEY_A, KEY_S, KEY_D, KEY_F, KEY_H, KEY_G, KEY_Z, KEY_X,
            /* 0x08 */ KEY_C, KEY_V, KEY_NONE, KEY_B, KEY_Q, KEY_W, KEY_E, KEY_R,
            /* 0x10 */ KEY_Y, KEY_T, KEY_1, KEY_2, KEY_3, KEY_4, KEY_6, KEY_5,
            /* 0x18 */ KEY_EQUAL, KEY_9, KEY_7, KEY_MINUS, KEY_8, KEY_0, KEY_RIGHTBRACE, KEY_O,
            /* 0x20 */ KEY_U, KEY_LEFTBRACE, KEY_I, KEY_P, KEY_ENTER, KEY_L, KEY_J, KEY_APOSTROPHE,
            /* 0x28 */ KEY_K, KEY_SEMICOLON, KEY_BACKSLASH, KEY_COMMA, KEY_SLASH, KEY_N, KEY_M, KEY_DOT,
            /* 0x30 */ KEY_TAB, KEY_SPACE, KEY_GRAVE, KEY_BACKSPACE, KEY_KPENTER, KEY_ESC, KEY_NONE, KEY_NONE,
            /* 0x38 */ KEY_LEFTSHIFT, KEY_CAPSLOCK, KEY_LEFTALT, KEY_LEFTCTRL,
            /* 0x3C */ KEY_RIGHTSHIFT, KEY_RIGHTALT, KEY_RIGHTCTRL, KEY_NONE,
            /* 0x40 */ KEY_NONE, KEY_KPDOT, KEY_NONE, KEY_KPASTERISK, KEY_NONE, KEY_KPPLUS, KEY_NONE, KEY_NONE,
            /* 0x48 */ KEY_NONE, KEY_NONE, KEY_NONE, KEY_KPSLASH, KEY_KPENTER, KEY_NONE, KEY_KPMINUS, KEY_NONE,
            /* 0x50 */ KEY_NONE, KEY_NONE, KEY_KP0, KEY_KP1, KEY_KP2, KEY_KP3, KEY_KP4, KEY_KP5,
            /* 0x58 */ KEY_KP6, KEY_KP7, KEY_NONE, KEY_KP8, KEY_KP9, KEY_NONE, KEY_NONE, KEY_NONE,
            /* 0x60 */ KEY_F5, KEY_F6, KEY_F7, KEY_F3, KEY_F8, KEY_F9, KEY_NONE, KEY_F11,
            /* 0x68 */ KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_NONE, KEY_F10, KEY_NONE, KEY_F12,
            /* 0x70 */ KEY_NONE, KEY_NONE, KEY_INSERT, KEY_HOME, KEY_PAGEUP, KEY_DELETE, KEY_F4, KEY_END,
            /* 0x78 */ KEY_F2, KEY_PAGEDOWN, KEY_F1, KEY_LEFT, KEY_RIGHT, KEY_DOWN, KEY_UP, KEY_NONE};

        return 8 + keys[nativeVirtualKey() & 127];     /* X11's offset, which the launcher subtracts */
    }
};
#define QKeyEvent MacKeyEvent

#endif
