/* Drives the launcher's windows as a player would and reads back rewraithed.ini. The answers of GitHub
 * and blender.org come from curl.c. */
#include "launcher_qt.h"

extern "C"
{
#include "controls.h"
#include "e3_levels.h"
#include "editor.h"
#include "joystick.h"
#include "lost_levels.h"
#include "proto_disc.h"
#include "qols.h"
#include "update_window.h"
#include <winhttp.h>
}
#include "../common/disc_image.h"

#include <linux/input-event-codes.h>
#include <sys/statvfs.h>

#include <QtWidgets>

#include <functional>

static int step;
static int failures;

static void check(bool ok, const char *what)
{
    if (!ok)
    {
        fprintf(stderr, "FAIL: %s\n", what);
        failures++;
    }
}

static QString iniPath() { return QCoreApplication::applicationDirPath() + "/rewraithed.ini"; }

static bool saved(const QByteArray &line)
{
    QFile file(iniPath());
    return file.open(QIODevice::ReadOnly) && file.readAll().split('\n').contains(line);
}

static QWidget *window(const char *title)
{
    for (QWidget *w : QApplication::topLevelWidgets())
    {
        if (w->isVisible() && w->windowTitle() == title)
        {
            return w;
        }
    }
    return nullptr;
}

static QAbstractButton *button(QWidget *in, const char *text)
{
    for (auto *b : in->findChildren<QAbstractButton *>())
    {
        if (b->text() == text)
        {
            return b;
        }
    }
    return nullptr;
}

/* the Yes or No check on the row of an option's label */
static QAbstractButton *option(QWidget *in, const char *label, const char *answer)
{
    for (auto *l : in->findChildren<QLabel *>())
    {
        for (auto *b : in->findChildren<QCheckBox *>())
        {
            if (l->text() == label && b->text() == answer && b->y() == l->y() && b->x() > l->x() && b->x() < l->x() + 400)
            {
                return b;
            }
        }
    }
    return nullptr;
}

/* the first control to the right of a label, where the window shows both */
template <class T> static T *beside(QWidget *in, const char *label)
{
    T *found = nullptr;
    for (auto *l : in->findChildren<QLabel *>())
    {
        for (auto *c : in->findChildren<T *>())
        {
            const bool row = l->isVisible() && l->text() == label && c->isVisible() && c->y() == l->y();
            if (row && c->x() > l->x() && (!found || c->x() < found->x()))
            {
                found = c;
            }
        }
    }
    return found;
}

/* a choice in a list, as the player makes it */
static void pick(QComboBox *box, int index)
{
    check(box != nullptr, "a list to choose from");
    if (box)
    {
        box->setCurrentIndex(index);
        emit box->activated(index);
    }
}

static bool press(QAbstractButton *b, const char *what)
{
    check(b != nullptr, what);
    if (b)
    {
        b->click();
    }
    return b != nullptr;
}

static void drive()
{
    /* A new timer each turn: one cannot fire again while a dialog it opened is up. */
    QTimer::singleShot(20, qApp, drive);

    QWidget *main = window("Rewraithed Launcher");
    QWidget *qols = window("QoLs");

    if (step == 0 && main)
    {
        step = 1;
        press(option(main, "VSync", "No"), "VSync No");
        check(saved("VSync=No"), "VSync=No saved");
        check(saved("PGXP=Yes"), "PGXP is on by default");
        check(saved("QuickMusic=Yes"), "QuickMusic is on by default");
        press(button(main, "QoLs"), "QoLs button"); /* returns once that window closes */
        check(saved("FireReaverLight=No"), "FireReaverLight=No saved");
        check(saved("QuickMusic=No"), "QuickMusic=No saved");
        check(saved("UncutDayNightCycle=No") && saved("DayNightCycle=No"), "the cycle of -uncut is off, and retail's was");
        check(saved("ButtonIcons=playstation"), "ButtonIcons=playstation saved");
        check(saved("NoPuzzleRespawn=Yes"), "the other options stay");
        step = 2;
        press(button(main, "Play"), "Play button"); /* -uncut with July 14: a message, and no game */
        check(step == 3, "-uncut asks for Retail");
        main->close();
    }
    else if (auto *message = qobject_cast<QMessageBox *>(window("-uncut")); step == 2 && message)
    {
        check(message->text().contains("Retail"), "the message names Retail");
        step = 3;
        message->accept();
    }
    else if (step == 1 && qols)
    {
        check(!option(qols, "Enable minimap", "Yes") && !option(qols, "Show collectibles on minimap", "Yes"),
              "the Qt launcher omits Windows-only minimap options");
        press(option(qols, "Enable Reaver dynamic lighting", "No"), "Reaver lighting No");
        press(option(qols, "Faster music change between areas", "No"), "Faster music change No");
        press(option(qols, "Day/Night Cycle", "No"), "Day/Night Cycle No");
        pick(beside<QComboBox>(qols, "Button icons in the hints"), ICONS_PLAYSTATION);
        press(button(qols, "OK"), "QoLs OK");
    }
}

/* a game beside the launcher, or in the AppImage's usr/games when none is there */
static void findGame()
{
    QTemporaryDir usr;
    QDir(usr.path()).mkdir("bin");
    const QString bin = usr.path() + "/bin";
    check(gameProgram(bin, "rewraithed") == bin + "/../games/rewraithed", "the AppImage's game");
    QFile game(bin + "/rewraithed");
    check(game.open(QIODevice::WriteOnly), "a game beside the launcher");
    check(gameProgram(bin, "rewraithed") == game.fileName(), "the game beside the launcher comes first");
}

static void write(const QString &path, const QByteArray &bytes)
{
    QFile file(path);
    check(file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size(), qPrintable(path));
}

static QByteArray read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

#define NEW "1111111111111111111111111111111111111111"
#define OWN "2222222222222222222222222222222222222222"
#define FILES "https://github.com/fmil95/rewraithed/releases/download/"

static QString answers;     /* the folder of curl.c */
static PortSettings settings;
static HWND owner;
static const QByteArray ours = "a_linux.tar.gz";

static QByteArray sha256(const QByteArray &bytes) { return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex(); }

/* the parts of GitHub's answer that the launcher reads. The checksum and the size are those of bytes. */
static QByteArray release(const QByteArray &tag, const QByteArray &commit, const QByteArray &file = ours,
                          const QByteArray &bytes = "x", const QByteArray &notes = "Notes")
{
    return "{\"tag_name\":\"" + tag + "\",\"target_commitish\":\"" + commit +
           "\",\"published_at\":\"2026-12-26T05:17:00Z\",\"assets\":[{\"size\":" + QByteArray::number(bytes.size()) +
           ",\"digest\":\"sha256:" + sha256(bytes) + "\",\"browser_download_url\":\"" FILES + tag + "/" + file +
           "\"}],\"body\":\"" + notes + "\"}";
}

static void answer(const QString &name, const QByteArray &bytes) { write(answers + "/" + name, bytes); }
static bool noAnswer(const QString &name) { return QFile::remove(answers + "/" + name); }
static QByteArray requests() { return read(answers + "/requests"); }

static void clearAnswers()
{
    for (const QString &name : QDir(answers).entryList(QDir::Files))
    {
        noAnswer(name);
    }
}

struct Browser : QObject
{
    Q_OBJECT
public:
    QString last;
public slots:
    void open(const QUrl &url) { last = url.toString(); }
};
static Browser browser;

/* the update window as the player sees it: "title | button | button" */
static QString view(QWidget *w)
{
    QMap<int, QString> buttons;
    QString title;
    for (auto *l : w->findChildren<QLabel *>())
    {
        title = l->y() == 50 ? l->text() : title;
    }
    for (auto *b : w->findChildren<QPushButton *>())
    {
        if (b->isVisible() && b->text() != "Open in Browser")
        {
            buttons[b->x()] = b->text();
        }
    }
    return (QStringList(title) + buttons.values()).join(" | ");
}

static QString detail(QWidget *w)
{
    for (auto *l : w->findChildren<QLabel *>())
    {
        if (l->y() == 76)
        {
            return l->text();
        }
    }
    return QString();
}

static QString notes(QWidget *w) { return w->findChild<QPlainTextEdit *>()->toPlainText(); }

static void choose(QWidget *w, int kind)
{
    pick(w->findChild<QComboBox *>(), kind);
}

static void key(QWidget *w, int code, Qt::Key name)
{
    QKeyEvent press(QEvent::KeyPress, name, Qt::NoModifier, code + 8, 0, 0);
    QApplication::sendEvent(w, &press);
}

/* Runs something that shows windows. Each step waits until it returns true, then the next one comes.
 * After the last one the windows close. With closes = false, they must do it themselves. */
using Steps = QList<std::function<bool()>>;
static void play(const char *name, const std::function<void()> &run, Steps steps, bool closes = true)
{
    QElapsedTimer clock;
    QTimer timer;
    QString last;
    QObject::connect(&timer, &QTimer::timeout,
                     [&]
                     {
                         if (QWidget *w = window("Update"))
                         {
                             last = view(w);
                         }
                         if ((!steps.isEmpty() || !closes) && clock.elapsed() < 4000)
                         {
                             if (!steps.isEmpty() && steps.first()())
                             {
                                 steps.removeFirst();
                                 clock.restart();
                             }
                             return;
                         }
                         for (const char *title : {"Update", "QoLs", "-uncut", "Game Version", "Lost Levels", "Load Lost Levels", "Load E3 Demo", "Cathedral Pinnacle",
                                                   "Rewraithed Editor", "Rewraithed Launcher"})
                         {
                             if (QWidget *w = window(title))
                             {
                                 auto *box = qobject_cast<QMessageBox *>(w);
                                 check(!box, qPrintable(QString("%1: a message that no step answers: %2").arg(name, box ? box->text() : "")));
                                 w->close();
                                 return;
                             }
                         }
                     });
    clock.start();
    timer.start(1);
    run();
    if (!steps.isEmpty())
    {
        fprintf(stderr, "FAIL: %s: stopped %d steps before the end (%s)\n", name, (int)steps.size(), qPrintable(last));
        failures++;
    }
}

/* steps that get the window with this title */
static Steps in(const char *title, const QList<std::function<bool(QWidget *)>> &steps)
{
    Steps all;
    for (const auto &step : steps)
    {
        all << [=]
        {
            QWidget *w = window(title);
            return w && step(w);
        };
    }
    return all;
}

/* the update window alone, with steps that get it. Its result. */
static int updates(const char *name, const QList<std::function<bool(QWidget *)>> &steps, bool closes = true)
{
    int result = 0;
    play(name, [&] { result = update_dialog(owner, &settings, nullptr, 96, nullptr); }, in("Update", steps), closes);
    return result;
}

static std::function<bool(QWidget *)> shows(const char *text)
{
    return [=](QWidget *w) { return view(w) == text; };
}

static std::function<bool(QWidget *)> presses(const char *text)
{
    return [=](QWidget *w) { return press(button(w, text), text); };
}

#define OFFER " | Skip This Update | Remind Me Later | Update Now"

/* the buttons and the texts in each state */
static void states()
{
    const QByteArray version = "v" + QString::fromWCharArray(REWRAITHED_VERSION).toUtf8();
    const QByteArray mine = version.mid(1);
    const struct
    {
        const char *name, *build;
        int nightly;
        QByteArray answer;
        const char *view;
        QString detail, notes;
    } rows[] = {
        {"stable", "stable", 0, release("v99.0", "main", ours, QByteArray(3000000, 'x')), "Stable 99.0 is out" OFFER,
         "December 26, 2026 - 3 MB - you have " + mine, "Notes"},
        {"nightly", OWN, 1, release("nightly", NEW), "Nightly 1111111 is out" OFFER,
         "December 26, 2026 - 0 MB - you have " + mine + " nightly 2222222", "Notes"},
        {"nothing newer", "stable", 0, release(version, "main"), "You have the latest stable version | Close",
         mine + " - December 26, 2026", "Notes"},
        {"the same nightly", OWN, 1, release("nightly", OWN), "You have the latest nightly build | Close",
         mine + " nightly 2222222 - December 26, 2026", "Notes"},
        {"back to stable", OWN, 0, release("v0.1", "main"), "Stable 0.1 is available | Close | Go Back to Stable",
         "December 26, 2026 - 0 MB - it can be older than yours (" + mine + " nightly 2222222)", "Notes"},
        {"no file", "stable", 0, release("v99.0", "main", "b.dmg"), "Stable 99.0 has no file for this system | Close",
         "You have " + mine, "Notes"},
        {"no answer", "stable", 0, "", "GitHub does not have this build now | Close | Try Again", "You have " + mine, ""},
        {"a fault", "stable", 0, "<html>", "GitHub's answer has a fault | Close | Try Again", "You have " + mine, ""},
        {"a long answer", "stable", 0, release("v99.0", "main", ours, "x", QByteArray(2000000, 'x')),
         "Could not reach GitHub | Close | Try Again", "You have " + mine, ""},
        {"own build", "", 0, release("v99.0", "main"), "This is not an official build | Close",
         "Only builds from the project's page update themselves. You have " + mine, ""},
    };
    for (const auto &row : rows)
    {
        clearAnswers();
        if (!row.answer.isEmpty())
        {
            answer(row.nightly ? "nightly" : "latest", row.answer);
        }
        port_settings_defaults(&settings);
        settings.nightly = row.nightly;
        update_build = row.build;
        updates(row.name, {shows(row.view), [&](QWidget *w)
                           {
                               check(detail(w) == row.detail, qPrintable(row.name + (": " + detail(w))));
                               check(notes(w) == row.notes, row.name);
                               check(w->findChild<QComboBox *>()->currentIndex() == row.nightly, row.name);
                               check(w->findChild<QCheckBox *>()->isVisible() == (*row.build != 0), row.name);
                               check(!w->findChild<QProgressBar *>()->isVisible(), row.name);
                               return true;
                           }});
        check(requests().isEmpty() == !*row.build, "only an own build asks nothing");
        check(read(answers + "/sent").toInt() <= (1 << 20) + 16384, "a long answer stops at its limit");
    }

    /* Try Again */
    clearAnswers();
    update_build = "stable";
    updates("try again", {shows("GitHub does not have this build now | Close | Try Again"),
                          [](QWidget *w)
                          {
                              answer("latest", release("v99.0", "main"));
                              return press(button(w, "Try Again"), "Try Again");
                          },
                          shows("Stable 99.0 is out" OFFER)});
}

template <class T> static int shown(QWidget *in)
{
    int n = 0;
    for (auto *c : in->findChildren<T *>())
    {
        n += c->isVisible();
    }
    return n;
}

/* what a layout has for L2 and R2 */
static bool looks(const char (*names)[24], const char *l2, const char *r2)
{
    return !strcmp(names[BIND_L2], l2) && !strcmp(names[BIND_R2], r2);
}

/* the row of the day and night cycle has the value of the game that Parameters starts */
static void dayNight()
{
    for (int uncut = 0; uncut < 2; uncut++)
    {
        const char *const was = uncut ? "Yes" : "No", *const now = uncut ? "No" : "Yes";
        const auto window = [&](const char *close)
        {
            play("the day and night cycle", [&] { qols_dialog(owner, &settings, uncut, nullptr, 96); },
                 in("QoLs", {[=](QWidget *w)
                             {
                                 QAbstractButton *old = option(w, "Day/Night Cycle", was);
                                 check(old && old->isChecked(), "the default of this game");
                                 press(option(w, "Day/Night Cycle", now), "the other answer");
                                 check(old && !old->isChecked(), "one answer at a time");
                                 return press(button(w, close), close);
                             }}), false);
        };
        port_settings_defaults(&settings);
        window("Cancel");
        check(!settings.dayNight && settings.uncutDayNight, "Cancel changes nothing");
        window("OK");
        check(settings.dayNight == !uncut && settings.uncutDayNight == !uncut, "OK changes this game only");
    }
}

/* the port's own hints: on for a new player, and the game reads the choice from the file */
static void hints()
{
    const auto window = [](bool on, const char *click, const char *close)
    {
        play("the hints", [] { qols_dialog(owner, &settings, 0, nullptr, 96); },
             in("QoLs", {[=](QWidget *w)
                         {
                             QAbstractButton *yes = option(w, "Hints", "Yes"), *no = option(w, "Hints", "No");
                             check(yes && no && yes->isChecked() == on && no->isChecked() == !on, "the answer before");
                             press(option(w, "Hints", click), click);
                             return press(button(w, close), close);
                         }}), false);
    };
    PortSettings defaults;
    port_settings_defaults(&defaults);
    settings = defaults;
    window(true, "No", "Cancel");
    check(settings.hints, "Cancel keeps the hints");
    window(true, "No", "OK");
    check(!settings.hints && settings.subtitles && settings.quickMusic, "OK changes the hints only");
    port_settings_save(&settings, QFile::encodeName(iniPath()).constData());
    check(saved("Hints=No"), "the choice is in the file");
    port_settings_load(&defaults, QFile::encodeName(iniPath()).constData());
    check(!defaults.hints, "the next start has the choice");
    window(false, "Yes", "OK");
    check(settings.hints, "on again");
}

/* a list of the QoLs window: what it has and shows. `choose` -1: the player does not touch it */
static void qolsList(const char *label, const char *name, const QStringList &list, const char *shown, int choose, const char *close = "OK")
{
    play(name, [] { qols_dialog(owner, &settings, 0, nullptr, 96); },
         in("QoLs", {[=](QWidget *w)
                     {
                         auto *box = beside<QComboBox>(w, label);
                         QStringList items;
                         for (int i = 0; box && i < box->count(); i++) items << box->itemText(i);
                         check(items == list && box && box->currentText() == shown && box->isEnabled() == (list.size() > 1), name);
                         if (choose >= 0) pick(box, choose);
                         return press(button(w, close), close);
                     }}), false);
}

/* the buttons that the game's hints show */
static void buttonIcons()
{
    const QStringList all = {"Automatic", "PlayStation", "Xbox", "Switch", "Keyboard"};
    static const char *const inFile[] = {"auto", "playstation", "xbox", "switch", "keyboard"};
    const auto icons = [&](const char *name, int shown, int choose, const char *close)
    {
        qolsList("Button icons in the hints", name, all, qPrintable(all[shown]), choose, close);
    };
    port_settings_defaults(&settings);
    settings.language = LANGUAGE_GERMAN;
    icons("the default is Automatic", ICONS_AUTO, -1, "OK");
    check(settings.buttonIcons == ICONS_AUTO, "OK without a choice keeps Automatic");
    for (int i = 0; i < all.size(); i++)
    {
        const QByteArray line = QByteArray("ButtonIcons=") + inFile[i];
        const int next = (i + 1) % all.size();
        write(iniPath(), "[Controls]\n" + line + "\n");
        port_settings_load(&settings, QFile::encodeName(iniPath()).constData());
        icons("the set of the file", i, next, "Cancel");
        icons("Cancel keeps the set", i, -1, "OK");
        icons("OK without a choice keeps the set", i, next, "OK");
        icons("OK keeps the choice", next, i, "OK");
        port_settings_save(&settings, QFile::encodeName(iniPath()).constData());
        check(saved(line), "the choice is in the file");
    }
    check(settings.language == LANGUAGE_GERMAN, "the language stays");
}

/* a complete copy of one language beside the launcher, as the game makes it */
struct CopiedLanguage
{
    const QString lost = QCoreApplication::applicationDirPath() + "/lost";

    explicit CopiedLanguage(const QString &folder)
    {
        check(!QDir(lost).exists() && QDir().mkpath(lost + "/" + folder), "a folder for the copy");
        write(lost + "/" + folder + "/COMPLETE.TXT", "");
    }
    ~CopiedLanguage() { QDir(lost).removeRecursively(); }
};

/* Without the Remaster's texts, the row of the subtitles is No and takes no click. The player's choice stays. */
static void subtitles()
{
    QTemporaryDir home;
    qputenv("HOME", QFile::encodeName(home.path()));
    const auto window = [](const char *name, bool found, bool on, const char *click, bool after)
    {
        play(name, [] { qols_dialog(owner, &settings, 0, nullptr, 96); },
             in("QoLs", {[=](QWidget *w)
                         {
                             QAbstractButton *yes = option(w, "Subtitles", "Yes"), *no = option(w, "Subtitles", "No");
                             check(yes && no && yes->isEnabled() == found && no->isEnabled() == found, "the row takes clicks");
                             check(yes && no && yes->isChecked() == on && no->isChecked() == !on, "the answer before");
                             press(option(w, "Subtitles", click), click);
                             check(yes && no && yes->isChecked() == after && no->isChecked() == !after, "the answer after");
                             return press(button(w, "OK"), "OK");
                         }}), false);
    };
    port_settings_defaults(&settings);
    window("no Remaster", false, false, "Yes", false);
    check(settings.subtitles, "the default waits for the Remaster");
    window("no Remaster, and a click on No", false, false, "No", false);
    check(settings.subtitles, "the default still waits");

    const QString game = home.path() + "/.local/share/Steam/steamapps/common/Soul Reaver I-II/1";
    QDir().mkpath(game + "/AREA");
    write(game + "/TEXTURES.BIG", "");
    window("the Remaster in Steam", true, true, "No", false);
    check(!settings.subtitles, "the player's No");
    window("the player's No stays", true, false, "Yes", true);
    check(settings.subtitles, "the player's Yes");

    const auto languages = [](const char *name, const QStringList &list, const char *shown, int choose)
    {
        qolsList("Text Language", name, list, shown, choose);
    };
    const QStringList all = {"English", "French", "German", "Italian", "Spanish"};
    languages("Steam's file does not tell a language", all, "English", -1);
    write(home.path() + "/.local/share/Steam/steamapps/appmanifest_2521380.acf", "\t\"language\"\t\t\"german\"\n");
    languages("the Remaster's language", all, "German", -1);
    check(settings.language == LANGUAGE_AUTO, "OK without a choice keeps it automatic");
    languages("he chooses Spanish", all, "German", 4);
    check(settings.language == LANGUAGE_SPANISH, "the choice");
    languages("the choice is there again", all, "Spanish", -1);
    QDir(home.path() + "/.local").removeRecursively();
    languages("without the Remaster there is only English", {"English"}, "English", -1);
    check(settings.language == LANGUAGE_SPANISH, "and the choice stays for later");

    const CopiedLanguage copy("text/de");
    settings.language = LANGUAGE_GERMAN;
    window("a copy of the German texts is enough", true, true, "Yes", true);
}

/* the language of the voices: English by default, whatever Steam and the texts have */
static void voices()
{
    QTemporaryDir home;
    qputenv("HOME", QFile::encodeName(home.path()));
    const auto languages = [](const char *name, const QStringList &list, const char *shown, int choose, const char *close = "OK")
    {
        qolsList("Voice Language", name, list, shown, choose, close);
    };
    const QStringList all = {"English", "French", "German", "Italian", "Spanish"};
    port_settings_defaults(&settings);
    settings.voices = LANGUAGE_GERMAN;
    languages("no files: only English", {"English"}, "English", -1);
    check(settings.voices == LANGUAGE_GERMAN, "the choice stays for later");

    const QString steam = home.path() + "/.local/share/Steam/steamapps/", game = steam + "common/Soul Reaver I-II/1";
    QDir().mkpath(game + "/AREA");
    write(game + "/TEXTURES.BIG", "");
    write(steam + "appmanifest_2521380.acf", "\t\"language\"\t\t\"german\"\n");
    port_settings_defaults(&settings);
    languages("Steam's language does not count", all, "English", 3, "Cancel");
    check(settings.voices == LANGUAGE_ENGLISH, "Cancel keeps the old one");
    languages("he chooses Italian", all, "English", 3);
    check(settings.voices == LANGUAGE_ITALIAN && settings.language == LANGUAGE_AUTO, "the texts stay");
    port_settings_save(&settings, QFile::encodeName(iniPath()).constData());
    check(saved("Voices=Italian"), "the choice is in the file");
    qolsList("Text Language", "the texts have their own", all, "German", 4);
    check(settings.voices == LANGUAGE_ITALIAN && settings.language == LANGUAGE_SPANISH, "the voices stay");
    languages("the choice is there again", all, "Italian", 0);
    check(settings.voices == LANGUAGE_ENGLISH, "back to English");

    QDir(home.path() + "/.local").removeRecursively();
    {
        const CopiedLanguage copy("voices/de");
        languages("a copy of German, without the Remaster", {"English", "German"}, "English", 1);
        check(settings.voices == LANGUAGE_GERMAN, "the second of the list is German");
        qolsList("Text Language", "it is no copy of the texts", {"English"}, "English", -1);
    }

    play("the rows", [] { qols_dialog(owner, &settings, 0, nullptr, 96); },
         in("QoLs", {[](QWidget *w)
                     {
                         const auto *voice = beside<QComboBox>(w, "Voice Language"), *text = beside<QComboBox>(w, "Text Language"),
                                    *icons = beside<QComboBox>(w, "Button icons in the hints");
                         check(voice && text && icons && text->y() - voice->y() == 32 && icons->y() - text->y() == 32, "the voices are above the texts");
                         return press(button(w, "Cancel"), "Cancel");
                     }}), false);
}

/* the Modern and the Classic layout, in the two windows with bindings */
static void controls()
{
    const ControlLayout *classic = &settings.layouts[CONTROLS_CLASSIC], *modern = &settings.layouts[CONTROLS_MODERN];
    PortSettings defaults;
    port_settings_defaults(&defaults);
    settings = defaults;
    const auto keys = [](const char *name, const QList<std::function<bool(QWidget *)>> &steps)
    {
        play(name, [] { controls_dialog(owner, &settings, nullptr, 96); }, in("Keyboard and Mouse", steps), false);
    };
    const auto pad = [](const char *name, const QList<std::function<bool(QWidget *)>> &steps)
    {
        play(name, [] { joystick_dialog(owner, &settings, nullptr, 96); }, in("Joystick", steps), false);
    };
    const auto choose = [](const char *text) { return [=](QWidget *w) { return press(button(w, text), text); }; };

    keys("the keys of both",
         {[](QWidget *w)
          {
              check(button(w, "Left Ctrl") && button(w, "Modern")->isChecked(), "the modern keys come first");
              return true;
          },
          choose("Classic"),
          [](QWidget *w)
          {
              check(!button(w, "Left Ctrl") && button(w, "V") && !button(w, "Modern")->isChecked(), "Classic shows its own keys");
              return true;
          },
          choose("OK")});
    check(settings.controls == CONTROLS_CLASSIC, "OK keeps the choice");
    check(!memcmp(modern, &defaults.layouts[CONTROLS_MODERN], sizeof(*modern)), "the modern keys stay");

    keys("Cancel", {choose("Modern"), choose("Cancel")});
    check(settings.controls == CONTROLS_CLASSIC, "Cancel changes nothing");

    /* a click on the key of an action, then the new key. The window takes the key a moment later. */
    const auto bind = [](const char *label, int code, Qt::Key name, const char *text)
    {
        return [=, sent = false](QWidget *w) mutable
        {
            if (!sent)
            {
                sent = press(beside<QPushButton>(w, label), label);
                key(w, code, name);
            }
            return beside<QPushButton>(w, label)->text() == text;
        };
    };
    settings = defaults;
    keys("one row to look",
         {[](QWidget *w)
          {
              check(!beside<QPushButton>(w, "Look Right") && !beside<QPushButton>(w, "Look Left"),
                    "Modern has no row for each side");
              check(shown<QPushButton>(w) == 13 * 2 + 3, "13 actions with two keys, and three buttons");
              check(beside<QComboBox>(w, "Look Around") && !beside<QComboBox>(w, "Aim"), "the mouse's action has the same name");
              return true;
          },
          bind("Look Around", KEY_L, Qt::Key_L, "L"), choose("Classic"),
          [](QWidget *w)
          {
              check(beside<QPushButton>(w, "Look Right") && beside<QPushButton>(w, "Look Left"),
                    "Classic has a row for each side");
              check(!beside<QPushButton>(w, "Look Around") && shown<QPushButton>(w) == 14 * 2 + 3, "and not Modern's");
              check(beside<QComboBox>(w, "Aim"), "and its name for the mouse's action");
              return true;
          },
          bind("Look Left", KEY_K, Qt::Key_K, "K"), choose("OK")});
    check(looks(modern->keys, "L", "L"), "Look Around is both buttons");
    check(looks(classic->keys, "Q", "K"), "Look Left is one");

    settings.controls = CONTROLS_MODERN;
    keys("a key of Look Around for another action", {bind("Feed", KEY_L, Qt::Key_L, "L"), choose("OK")});
    check(!strcmp(modern->keys[BIND_CIRCLE], "L") && looks(modern->keys, "E", "E"), "the two change places");
    keys("no key to look", {bind("Look Around", KEY_BACKSPACE, Qt::Key_Backspace, "-"), choose("OK")});
    check(looks(modern->keys, "", ""), "Backspace clears both");

    pad("one row to look, pad",
        {[](QWidget *w)
         {
             auto *box = beside<QComboBox>(w, "Look Around");
             check(!beside<QComboBox>(w, "Look Left") && shown<QComboBox>(w) == 13, "Modern has one row to look");
             check(box && box->currentText() == "RT / R2", "with one button");
             pick(box, 5);
             return true;
         },
         choose("Classic"),
         [](QWidget *w)
         {
             check(beside<QComboBox>(w, "Look Right") && beside<QComboBox>(w, "Look Left"), "Classic has a row for each side");
             check(!beside<QComboBox>(w, "Look Around") && shown<QComboBox>(w) == 14, "and not Modern's");
             return true;
         },
         choose("OK")});
    check(looks(modern->joy, "leftshoulder", "leftshoulder"), "Look Around is both buttons of the pad");

    strcpy(settings.layouts[CONTROLS_CLASSIC].joy[BIND_L1], "x");
    strcpy(settings.layouts[CONTROLS_MODERN].joy[BIND_L1], "x");
    strcpy(settings.layouts[CONTROLS_MODERN].keys[BIND_CROSS], "J");
    pad("the buttons of one", {choose("Modern"), choose("Defaults"), choose("OK")});
    check(settings.controls == CONTROLS_MODERN, "the choice stays");
    check(!strcmp(modern->joy[BIND_L1], "lefttrigger"), "Defaults is for the buttons shown");
    check(!strcmp(classic->joy[BIND_L1], "x") && !strcmp(modern->keys[BIND_CROSS], "J"), "and for nothing else");
}

/* the kind of builds: saved at once, and only where it differs from the launcher's own */
static void picker()
{
    clearAnswers();
    answer("latest", release("v99.0", "main", ours, "x", "stable notes"));
    answer("nightly", release("nightly", NEW, ours, "x", "nightly notes"));
    for (const char *build : {"stable", OWN})
    {
        const bool nightly = *build != 's';
        port_settings_defaults(&settings);
        write(iniPath(), "");
        update_build = build;
        updates("picker", {[&](QWidget *w)
                           {
                               check(w->findChild<QComboBox *>()->currentIndex() == nightly, "the launcher's own kind first");
                               choose(w, !nightly);
                               check(saved(nightly ? "Nightly=No" : "Nightly=Yes"), "saved at once");
                               check(view(w) == "Looking for updates... | Close" && notes(w).isEmpty(), "a new check");
                               return true;
                           },
                           [&](QWidget *w) { return notes(w) == (nightly ? "stable notes" : "nightly notes"); },
                           [&](QWidget *w)
                           {
                               choose(w, nightly);
                               check(!saved("Nightly=No") && !saved("Nightly=Yes"), "the own kind is not saved");
                               return true;
                           },
                           [&](QWidget *w) { return notes(w) == (nightly ? "nightly notes" : "stable notes"); }});
    }

    /* the answer for nightlies comes after the player went back to stable */
    update_build = "stable";
    port_settings_defaults(&settings);
    settings.nightly = 1;
    answer("nightly.hang", "0");
    noAnswer("sent");
    updates("a late answer", {[](QWidget *) { return requests().contains("nightly"); },
                              [](QWidget *w)
                              {
                                  choose(w, 0);
                                  return true;
                              },
                              shows("Stable 99.0 is out" OFFER),
                              [](QWidget *)
                              {
                                  noAnswer("sent");
                                  noAnswer("nightly.hang");
                                  return true;
                              },
                              [](QWidget *) { return QFile::exists(answers + "/sent"); },
                              [n = 0](QWidget *w) mutable
                              {
                                  check(notes(w) == "stable notes", "a late answer is ignored");
                                  return ++n == 20;
                              }});
}

/* skip and later, the check at start, and the browser */
static void choices()
{
    clearAnswers();
    answer("latest", release("v99.0", "main"));
    update_build = "stable";
    port_settings_defaults(&settings);
    write(iniPath(), "");
    check(updates("later", {shows("Stable 99.0 is out" OFFER), presses("Remind Me Later")}) == UPDATE_NEWER, "still out");
    check(read(iniPath()).isEmpty(), "Remind Me Later saves nothing");
    updates("skip", {shows("Stable 99.0 is out" OFFER), presses("Skip This Update")});
    check(saved("SkippedUpdate=99.0"), "the skipped version");
    updates("a check by hand", {shows("Stable 99.0 is out" OFFER)});
    check(saved("SkippedUpdate="), "a check by hand forgets the skipped version");

    updates("check at start", {[](QWidget *w)
                               {
                                   auto *box = button(w, "Check for updates when the launcher starts");
                                   check(box && box->isChecked(), "the check at start is on");
                                   press(box, "check at start");
                                   check(saved("CheckForUpdates=No"), "off");
                                   press(box, "check at start");
                                   check(saved("CheckForUpdates=Yes"), "on");
                                   return true;
                               }});

    updates("browser", {[](QWidget *w)
                        {
                            press(button(w, "Open in Browser"), "Open in Browser");
                            check(browser.last == "https://github.com/fmil95/rewraithed/releases/latest", "the stable page");
                            choose(w, 1);
                            press(button(w, "Open in Browser"), "Open in Browser");
                            check(browser.last == "https://github.com/fmil95/rewraithed/releases/tag/nightly", "the nightly page");
                            choose(w, 0);
                            return true;
                        }});

    /* not in an AppImage, started from the AppImage of another program, and on macOS: the browser gets the file */
    for (const char *folder : {"", "/other"})
    {
        qputenv("APPDIR", folder);
        browser.last.clear();
        updates("download", {shows("Stable 99.0 is out | Skip This Update | Remind Me Later | Download"), presses("Download"),
                             [](QWidget *) { return browser.last == FILES "v99.0/a_linux.tar.gz"; }});
    }
    qputenv("APPDIR", QFile::encodeName(QCoreApplication::applicationDirPath()));
    check(!requests().contains("/download/"), "the launcher itself downloads nothing");
}

/* the AppImage replaces itself, and nothing else in its folder */
static void installUpdate()
{
    QTemporaryDir folder;
    QTemporaryDir made;
    const QString appImage = folder.path() + "/My Rewraithed";
    const auto entries = [&] { return QDir(folder.path()).entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot); };
    const QStringList before = {"disc", "My Rewraithed", "rewraithed.ini"};

    QDir(made.path()).mkpath("rewraithedv99.0_linux/disc");
    const QString program = made.path() + "/rewraithedv99.0_linux/Rewraithed";
    QByteArray noise(3000000, 0); /* some megabytes for the progress, which gzip cannot make smaller */
    QRandomGenerator(1).fillRange(reinterpret_cast<quint32 *>(noise.data()), noise.size() / 4);
    write(program, "#!/bin/sh\necho new > \"${0%/*}/started\"\nexit\n" + noise);
    QFile::setPermissions(program, QFile::Permissions(0x7755));
    check(QProcess::execute("bsdtar", {"-C", made.path(), "-czf", made.path() + "/good", "rewraithedv99.0_linux"}) == 0, "bsdtar");
    const QByteArray good = read(made.path() + "/good");
    QByteArray changed = good;
    changed[changed.size() / 2] = changed[changed.size() / 2] ^ 1;

    clearAnswers();
    write(appImage, "old");
    write(folder.path() + "/rewraithed.ini", "settings");
    QDir(folder.path()).mkdir("disc");
    qputenv("APPIMAGE", QFile::encodeName(appImage));
    update_build = "stable";
    port_settings_defaults(&settings);
    answer("latest", release("v99.0", NEW, ours, good));

    /* no download, or one that is not the file of the answer */
    const struct
    {
        const char *name;
        QByteArray file;
        const char *view;
    } rows[] = {
        {"no file", "", "GitHub does not have this build now | Close | Try Again"},
        {"a changed file", changed, "The download is damaged, so it was not installed | Close | Try Again"},
        {"a cut file", good.left(good.size() / 2), "The download is damaged, so it was not installed | Close | Try Again"},
        {"a longer file", good + QByteArray(1000000, 'x'), "Could not download the update | Close | Try Again"},
    };
    for (const auto &row : rows)
    {
        row.file.isEmpty() ? (void)noAnswer(ours) : answer(ours, row.file);
        updates(row.name, {shows("Stable 99.0 is out" OFFER), presses("Update Now"), shows(row.view)});
        check(read(appImage) == "old" && entries() == before, row.name);
    }
    check(read(answers + "/sent").toInt() <= good.size() + 16384, "a longer file stops at the size in the answer");

    /* the right checksum, but not an archive */
    answer("latest", release("v99.0", NEW, ours, "not an archive"));
    answer(ours, "not an archive");
    updates("not an archive", {shows("Stable 99.0 is out" OFFER), presses("Update Now"),
                               shows("Not installed. The old version stays | Close | Try Again")});
    check(read(appImage) == "old" && entries() == before, "not an archive: the old version stays");

    /* Enter and Escape, as the window can open while the player types */
    answer("latest", release("v99.0", NEW, ours, good));
    answer(ours, good);
    noAnswer("requests");
    updates("keys", {shows("Stable 99.0 is out" OFFER),
                     [n = 0](QWidget *w) mutable
                     {
                         key(w, 28, Qt::Key_Return);
                         return ++n == 5;
                     },
                     [](QWidget *w)
                     {
                         key(w, 1, Qt::Key_Escape);
                         return true;
                     }});
    check(!requests().contains("/download/"), "Enter installs nothing");

    /* the second click of a double click does not press Cancel */
    answer("a_linux.tar.gz.hang", "0");
    updates("a double click", {shows("Stable 99.0 is out" OFFER),
                               [](QWidget *w)
                               {
                                   const QPoint place = button(w, "Update Now")->geometry().center();
                                   button(w, "Update Now")->click();
                                   if (auto *next = qobject_cast<QPushButton *>(w->childAt(place)))
                                   {
                                       next->click();
                                   }
                                   check(view(w) == "Stable 99.0 is out | Cancel", "a double click starts the download");
                                   return true;
                               }});
    noAnswer("a_linux.tar.gz.hang");

    /* Cancel, or the close button, at the start, in the middle and while it gets nothing */
    for (const char *at : {"0", "2000000"})
    {
        for (const bool close : {false, true})
        {
            QElapsedTimer clock;
            answer("a_linux.tar.gz.hang", at);
            QList<std::function<bool(QWidget *)>> steps = {
                               shows("Stable 99.0 is out" OFFER),
                               [](QWidget *w)
                               {
                                   noAnswer("sent"); /* the answer of the check */
                                   return press(button(w, "Update Now"), "Update Now");
                               },
                               [&](QWidget *w)
                               {
                                   if (*at == '2' && detail(w) != "Downloading: 2 of 3 MB")
                                   {
                                       return false;
                                   }
                                   check(view(w) == "Stable 99.0 is out | Cancel", "only Cancel while it downloads");
                                   check(detail(w).startsWith("Downloading: "), "the progress");
                                   auto *bar = w->findChild<QProgressBar *>();
                                   check(bar->isVisible() && bar->maximum() == good.size() / 1024, "the progress bar");
                                   check(*at != '2' || (bar->value() > 1400 && bar->value() < 2000), "the bar's place");
                                   check(!button(w, "Check for updates when the launcher starts")->isVisible(), "the bar's place is free");
                                   check(!w->findChild<QComboBox *>()->isEnabled(), "one kind of builds for a download");
                                   clock.start();
                                   close ? (void)w->close() : (void)button(w, "Cancel")->click();
                                   return true;
                               }};
            if (!close)
            {
                steps << [&](QWidget *w)
                {
                    check(view(w) == "Stable 99.0 is out" OFFER, "back after Cancel");
                    return true;
                };
            }
            updates("cancel", steps);
            check(clock.elapsed() < 1000, "the window closes at once");
            check(read(appImage) == "old" && entries() == before, "Cancel writes nothing");
            noAnswer("a_linux.tar.gz.hang");
            for (int i = 0; i < 1000 && read(answers + "/sent").isEmpty(); i++)
            {
                QThread::msleep(10);
            }
            check(!read(answers + "/sent").isEmpty() && read(answers + "/sent").toInt() < good.size(), "Cancel ends the download");
        }
    }

    /* a second try after Cancel, from a nightly back to stable */
    update_build = OWN;
    settings.nightly = 0;
    answer("a_linux.tar.gz.hang", "0");
    const int result = updates("install", {shows("Stable 99.0 is available | Close | Go Back to Stable"), presses("Go Back to Stable"),
                                           presses("Cancel"),
                                           [](QWidget *w)
                                           {
                                               noAnswer("a_linux.tar.gz.hang");
                                               return press(button(w, "Go Back to Stable"), "a second try");
                                           }}, false);
    check(result == UPDATE_INSTALLED, "the update");
    check(read(appImage) == read(program), "the new version");
    for (int i = 0; i < 200 && read(folder.path() + "/started").isEmpty(); i++)
    {
        QThread::msleep(10);
    }
    check(read(folder.path() + "/started") == "new\n", "the new version starts");
    check(read(folder.path() + "/rewraithed.ini") == "settings", "the settings stay");
    check(entries() == QStringList({"disc", "My Rewraithed", "rewraithed.ini", "started"}), "only the new version in the folder");

    /* the system cannot start the new version, but the old one is gone */
    write(program, "no program");
    check(QProcess::execute("bsdtar", {"-C", made.path(), "-czf", made.path() + "/bad", "rewraithedv99.0_linux"}) == 0, "bsdtar");
    answer("latest", release("v99.0", NEW, ours, read(made.path() + "/bad")));
    answer(ours, read(made.path() + "/bad"));
    check(updates("no start", {shows("Stable 99.0 is available | Close | Go Back to Stable"), presses("Go Back to Stable")}, false) == UPDATE_INSTALLED,
          "installed, also without a start");
    check(read(appImage) == "no program", "the version that does not start");
}

/* the window that opens by itself, or not */
static void alert(QApplication &app)
{
    static const struct
    {
        const char *name, *build, *ini, *button;
        bool opens;
    } rows[] = {
        {"on by default", "stable", "", "Update!", true},
        {"a nightly", OWN, "", "Update!", true},
        {"nightlies in a stable build", "stable", "Nightly=Yes\n", "Update!", true},
        {"another skipped version", "stable", "SkippedUpdate=98.0\n", "Update!", true},
        {"a skipped version", "stable", "SkippedUpdate=99.0\n", "Update!", false},
        {"a skipped nightly", OWN, "SkippedUpdate=1111111\n", "Update!", false},
        {"back to stable", OWN, "Nightly=No\n", "Update", false},
        {"off", "stable", "CheckForUpdates=No\n", "Update", false},
        {"an own build", "", "", "Update", false},
        {"no answer", "stable", "", "Update", false},
    };
    for (const auto &row : rows)
    {
        const bool asks = *row.build && strcmp(row.name, "off") != 0;
        clearAnswers();
        if (strcmp(row.name, "no answer") != 0)
        {
            answer("latest", release("v99.0", "main"));
            answer("nightly", release("nightly", NEW));
        }
        write(iniPath(), QByteArray("[Game]\n") + row.ini);
        update_build = row.build;
        play(row.name, [&] { startLauncher(app); },
             {[&]
              {
                  QWidget *main = window("Rewraithed Launcher");
                  return main && (row.opens ? window("Update") != nullptr : button(main, row.button) != nullptr);
              },
              [&, n = 0]() mutable
              {
                  check((window("Update") != nullptr) == row.opens, row.name);
                  check(button(window("Rewraithed Launcher"), row.button) != nullptr, row.name);
                  return ++n == (row.opens ? 1 : 100);
              }});
        check(requests().count('\n') == asks, row.name);
    }

    /* another window is open when the answer comes: only the button tells */
    clearAnswers();
    answer("latest", release("v99.0", "main"));
    answer("latest.hang", "0");
    write(iniPath(), "");
    update_build = "stable";
    QWidget *main = nullptr;
    play("another window", [&] { startLauncher(app); },
         {[&]
          {
              if ((main = window("Rewraithed Launcher")))
              {
                  QTimer::singleShot(0, main, [=] { button(main, "QoLs")->click(); });
              }
              return main != nullptr;
          },
          [] { return window("QoLs") && QFile::remove(answers + "/latest.hang"); },
          [&] { return button(main, "Update!") != nullptr; },
          [&]
          {
              check(!window("Update"), "no alert over another window");
              return press(button(window("QoLs"), "Cancel"), "QoLs Cancel");
          },
          [&, n = 0]() mutable
          {
              check(!window("Update"), "also not after it");
              return ++n == 50;
          },
          [&]
          {
              QTimer::singleShot(0, main, [=] { button(main, "Update!")->click(); });
              return true;
          },
          [] { return window("Update") && view(window("Update")) == "Stable 99.0 is out" OFFER; },
          /* an option of the main window keeps what the update window saved */
          [] { return press(button(window("Update"), "Skip This Update"), "Skip This Update"); },
          [&] { return window("Update") == nullptr && press(option(main, "VSync", "No"), "VSync"); }});
    check(saved("SkippedUpdate=99.0") && saved("VSync=No"), "the main window keeps the skipped version");

    /* the check at start answers after the player chose the other kind of builds */
    clearAnswers();
    answer("nightly", release("nightly", NEW));
    answer("nightly.hang", "0");
    answer("latest", release("v0.1", "main"));
    write(iniPath(), "[Game]\nNightly=Yes\n");
    play("a late check at start", [&] { startLauncher(app); },
         {[&]
          {
              if ((main = window("Rewraithed Launcher")))
              {
                  QTimer::singleShot(0, main, [=] { button(main, "Update")->click(); });
              }
              return main != nullptr;
          },
          []
          {
              QWidget *w = window("Update");
              if (w)
              {
                  choose(w, 0);
              }
              return w != nullptr;
          },
          [] { return view(window("Update")) == "You have the latest stable version | Close"; },
          [] { return press(button(window("Update"), "Close"), "Close") && noAnswer("nightly.hang"); },
          [&, n = 0]() mutable
          {
              check(!window("Update") && button(main, "Update"), "no alert for the other kind");
              return ++n == 100;
          }});
}

/* Play with -uncut in a game folder of its own, where a small script stands in for the game */
struct UncutGame
{
    QTemporaryDir folder;
    QFile program{QCoreApplication::applicationDirPath() + "/rewraithed"};

    UncutGame()
    {
        qputenv("APPIMAGE", QFile::encodeName(path("x")));
        qputenv("HOME", QFile::encodeName(folder.path()));     /* Steam is looked for in it */
        write(program.fileName(), "#!/bin/sh\n: > started\n");
        program.setPermissions(QFile::Permissions(0x7755));
        for (const char *name : {"proto", "lost", "old", "none"})
        {
            QDir(folder.path()).mkdir(name);
        }
        retailDisc("disc");
        writeIni();
    }
    ~UncutGame() { program.remove(); }

    QString path(const QString &name) const { return folder.path() + "/" + name; }
    void writeIni(const QByteArray &parameters = "-uncut") const
    {
        write(path("rewraithed.ini"), "[Game]\nGameVersion=Retail\nParameters=" + parameters + "\n[Folders]\nProto=" + QFile::encodeName(path("old")) + "\n");
    }
    void retailDisc(const QString &name) const
    {
        QDir(folder.path()).mkpath(name);
        disc_retail();
        disc_write(QFile::encodeName(path(name + "/game.bin")), WHOLE_SECTOR, IMAGE_SECTORS);
    }
    /* the prototypes' discs in that folder, but not the one that is missing */
    void discs(const QString &name, int missing = -1) const
    {
        for (int disc = 0; disc < PROTO_DISC_COUNT; disc++)
        {
            const QString image = path(name + "/" + QString::number(disc) + ".img");
            QDir().mkpath(QFileInfo(image).path());
            disc_prototype(disc);
            disc_write(QFile::encodeName(image), SECTOR, IMAGE_SECTORS);
            if (disc == missing)
            {
                QFile::remove(image);
            }
        }
    }
    void lostLevels(int version) const { write(path("lost/index.txt"), "version " + QByteArray::number(version) + "\n"); }
    void readyLostLevels() const
    {
        for (int version = 1; !lost_levels_ready() && version < 1000; version++)
        {
            lostLevels(version);
        }
    }
    void pinnacle() const
    {
        QDir(folder.path()).mkpath("lost/kain2/area/cathy/bin");
        write(path("lost/kain2/area/cathy/bin/cathy56.drm"), "");
        write(path("lost/kain2/area/cathy/bin/cathy56.crm"), "");
        write(path("lost/units.txt"), "cathy56 = cathy55\n");
    }
    /* Defiance Remastered in Steam or in another folder, but its file has no levels */
    void damagedDefiance(const QString &game = ".local/share/Steam/steamapps/common/Legacy of Kain Defiance Remastered") const
    {
        QDir(folder.path()).mkpath(game);
        write(path(game + "/bigfile.x64.dat"), QByteArray(4, 0));
    }
    QString chosen(const QByteArray &key) const
    {
        for (const QByteArray &line : read(path("rewraithed.ini")).split('\n'))
        {
            if (line.startsWith(key + "="))
            {
                return QFile::decodeName(line.mid(key.size() + 1)).replace('\\', '/');
            }
        }
        return QString();
    }
    bool started()
    {
        for (int i = 0; i < 100 && !QFile::exists(path("started")); i++)
        {
            QThread::msleep(10);
        }
        return QFile::remove(path("started"));
    }
};

/* a message with this text, and the player's answer */
static std::function<bool()> message(const char *title, const QString &text, const char *answer)
{
    return [=]
    {
        auto *box = qobject_cast<QMessageBox *>(window(title));
        if (!box)
        {
            return false;
        }
        check(box->text() == text, qPrintable("the message: " + box->text() + "\nis not: " + text));
        return press(box->button(*answer == 'Y' ? QMessageBox::Yes : *answer == 'N' ? QMessageBox::No : QMessageBox::Ok), answer);
    };
}

/* the folder picker: a folder, or "" for Cancel */
static std::function<bool()> picks(const char *title, const QString &folder)
{
    return [=]
    {
        auto *dialog = qobject_cast<QFileDialog *>(window(title));
        if (!dialog)
        {
            return false;
        }
        dialog->setDirectory(folder);
        folder.isEmpty() ? dialog->reject() : static_cast<QDialog *>(dialog)->accept();
        return true;
    };
}

/* what -uncut needs: the message names what is missing, until the folder that the player picks has it */
static void uncut(QApplication &app)
{
    static const char *const names[] = {"February 4, 1999", "February 16, 1999", "April 14, 1999", "May 12, 1999"};
    static_assert(std::size(names) == PROTO_DISC_COUNT);
    static const char *const lostLevels = "-uncut needs the Lost Levels (the Undercity and other cut areas). They aren't loaded, or were "
        "loaded with an older version of Rewraithed.\n\nLoad the Lost Levels now, then play? This takes a minute or two.";
    const QString defiance = "-uncut needs the Cathedral Pinnacle. It comes from Legacy of Kain: Defiance Remastered, which wasn't found "
        "in Steam's libraries.\n\nChoose the folder it is installed in?";

    const auto needs = [](const QList<int> &discs, const QString &question, bool pinnacle = true, bool lostLevels = true)
    {
        QString text = "-uncut needs these, which weren't found:\n";
        for (int disc : discs)
        {
            text += QString::fromUtf8("\u2022 the ") + names[disc] + " prototype\n";
        }
        return text + (lostLevels ? QString::fromUtf8("\u2022 the Lost Levels, from Soul Reaver 1 & 2 Remastered (asked for next)\n") : QString()) +
               (pinnacle ? QString::fromUtf8("\u2022 the Cathedral Pinnacle, from Defiance Remastered (asked for next)\n") : QString()) +
               "\nEach prototype is your own disc image (its .cue and .bin, or a .bin or .img alone), in a folder with any name. "
               "Load Earlier Areas can also unpack it from its archive (.7z or .zip).\n\n" + question;
    };
    const auto first = [](const QString &folder)
    { return "It was looked for in:\n" + folder + "\n\nDo you want to find the folder that has it?"; };
    const auto again = [](const QString &folder)
    { return "It isn't in that folder either:\n" + folder + "\n\nDo you want to choose another folder?"; };
    const auto run = [&](const char *name, Steps steps)
    {
        steps.prepend([]
                      {
                          QWidget *main = window("Rewraithed Launcher");
                          if (main)
                          {
                              QTimer::singleShot(0, main, [=] { button(main, "Play")->click(); });
                          }
                          return main != nullptr;
                      });
        play(name, [&] { startLauncher(app); }, steps);
    };
    const auto lost = message("Lost Levels", lostLevels, "No");
    const auto pinnacle = [&](const char *button) { return message("Cathedral Pinnacle", defiance, button); };
    const auto picksDefiance = [](const QString &folder)
    { return picks("The folder Legacy of Kain: Defiance Remastered is installed in", folder); };
    /* the folder old has no discs: the player picks another one, and then the rest */
    const auto pickFirst = [&](const UncutGame &game, const char *folder, const Steps &rest)
    {
        return Steps{message("-uncut", needs({0, 1, 2, 3}, first(game.path("old"))), "Yes"),
                     picks("-uncut", *folder ? game.path(folder) : QString())} + rest;
    };

    {
        UncutGame game;
        const QString old = game.path("old");

        run("nothing there", {message("-uncut", needs({0, 1, 2, 3}, first(old)), "No")});
        check(game.chosen("Proto") == old, "No keeps the folder");
        run("cancel", pickFirst(game, "", {}));
        check(game.chosen("Proto") == old, "Cancel keeps the folder");

        /* a folder with three of the four, and then the right one */
        game.discs("three", PROTO_DISC_APRIL);
        game.discs("any name");
        run("another folder", pickFirst(game, "three",
                                        {message("-uncut", needs({2}, again(game.path("three"))), "Yes"), picks("-uncut", game.path("none")),
                                         message("-uncut", needs({0, 1, 2, 3}, again(game.path("none"))), "Yes"), picks("-uncut", game.path("any name")), pinnacle("No")}));
        check(game.chosen("Proto") == game.path("any name"), "the picked folder is saved");

        game.writeIni();
        run("no after a wrong folder", pickFirst(game, "three", {message("-uncut", needs({2}, again(game.path("three"))), "No")}));
        check(game.chosen("Proto") == old, "No keeps the folder, also after a wrong one");
        run("cancel after a wrong folder", pickFirst(game, "three", {message("-uncut", needs({2}, again(game.path("three"))), "Yes"), picks("-uncut", "")}));
        check(game.chosen("Proto") == old, "Cancel keeps the folder, also after a wrong one");

        /* a game folder, which has them in its proto folder */
        game.discs("other game/proto");
        run("a game folder", pickFirst(game, "other game", {pinnacle("No")}));
        check(game.chosen("Proto") == game.path("other game/proto"), "the proto folder inside is saved");
        game.writeIni();
        game.discs("third game/proto/mine", PROTO_DISC_MAY);
        run("a game folder without May", pickFirst(game, "third game", {message("-uncut", needs({3}, again(game.path("third game"))), "No")}));

        /* a folder of the player's own that also has an empty proto folder */
        QDir(game.path("any name")).mkdir("proto");
        run("not the folder inside", pickFirst(game, "any name", {pinnacle("No")}));
        check(game.chosen("Proto") == game.path("any name"), "the folder itself is saved");
        check(!game.started(), "no game without the files");

        game.writeIni();
        game.damagedDefiance();
        run("Steam has Defiance", {message("-uncut", needs({0, 1, 2, 3}, first(old), false), "No")});
        QDir(game.path(".local")).removeRecursively();
        /* a new conversion of the Lost Levels takes the converted Pinnacle away */
        game.pinnacle();
        run("the Pinnacle of old Lost Levels", {message("-uncut", needs({0, 1, 2, 3}, first(old)), "No")});
        game.readyLostLevels();
        run("only the discs missing", {message("-uncut", needs({0, 1, 2, 3}, first(old), false, false), "No")});
    }

    UncutGame game;
    for (int disc = 0; disc < PROTO_DISC_COUNT; disc++)
    {
        game.discs("proto", disc);
        run(names[disc], {message("-uncut", needs({disc}, first(game.path("old"))), "No")});
    }
    game.discs("proto");

    /* Defiance comes before the Lost Levels. Steam does not have it: its folder is asked for until it is right */
    run("no Defiance", {pinnacle("No")});
    run("cancel, then no", {pinnacle("Yes"), picksDefiance(""), pinnacle("No")});
    run("no Defiance in the folder", {pinnacle("Yes"), picksDefiance(game.path("none")),
                                      message("Cathedral Pinnacle", "That folder doesn't have the Defiance Remaster's files (bigfile.x64.dat):\n" +
                                          game.path("none") + "\n\n" + defiance, "No")});
    game.damagedDefiance("defiance");
    run("a picked Defiance, then the Lost Levels", {pinnacle("Yes"), picksDefiance(game.path("defiance")), lost});
    run("Defiance is picked one time only", {lost});
    check(!game.started(), "no game without Defiance and the Lost Levels");

    /* the folder that he picked is wrong after all: he can pick another one */
    const auto damaged = message("Cathedral Pinnacle", "Cathedral Pinnacle couldn't be converted.\n\nThe Defiance Remaster's "
        "bigfile.x64.dat doesn't have the level CATHY56A (Cathedral Pinnacle).", "OK");
    game.readyLostLevels();
    run("a damaged Defiance", {damaged});
    run("another one after the damaged Defiance", {pinnacle("No")});
    check(!game.started(), "no game without the Pinnacle");

    game.pinnacle();
    game.lostLevels(1);
    run("the Pinnacle of old Lost Levels", {pinnacle("No")});
    game.damagedDefiance();
    run("Defiance in Steam, old Lost Levels", {lost});

    /* Steam does not have the Remaster: its folder is asked for until it is right */
    const QString remaster = "Soul Reaver 1 & 2 Remastered wasn't found in Steam's libraries. The Lost Levels come from its files.\n\n"
        "Choose the folder it is installed in (Soul Reaver I-II)?";
    run("no Remaster", {message("Lost Levels", lostLevels, "Yes"), message("Load Lost Levels", remaster, "Yes"),
                        picks("The folder Soul Reaver 1 & 2 Remastered is installed in (Soul Reaver I-II)", game.path("none")),
                        message("Load Lost Levels", "That folder doesn't have the Remaster's files (TEXTURES.BIG and the AREA folder, in "
                            "Soul Reaver I-II/1):\n" + game.path("none") + "\n\n" + remaster, "No")});
    check(!game.started(), "no game without the Lost Levels");

    game.readyLostLevels();
    QFile::remove(game.path("lost/units.txt"));
    run("a damaged Defiance in Steam", {damaged});
    check(!game.started(), "no game after a failed conversion");
    game.writeIni("");
    run("no question without -uncut", {});
    check(game.started(), "the game starts without -uncut");
    game.writeIni();
    QDir(game.path(".local")).removeRecursively();
    game.pinnacle();
    run("all there", {});
    check(game.started(), "the game starts");

    /* the game's own disc is found in the same way */
    const QString image = "The disc image of Soul Reaver (the US release: its .cue and .bin, or its .bin or .img alone) wasn't found.\n\n";
    game.retailDisc("other game/disc");
    QFile::remove(game.path("disc/game.bin"));
    disc_set_date(1999, 7, 14);
    disc_write(QFile::encodeName(game.path("none/july.bin")), WHOLE_SECTOR, IMAGE_SECTORS);
    const QString july = "The game needs the disc image of the US release of Soul Reaver. This one is not it:\n" + game.path("none/july.bin") +
                         "\n\nIt is the July 14, 1999 prototype, which is another Game Version in the launcher.\n\n";
    run("the disc of a game folder", {message("Game Version", image + first(game.path("disc")), "Yes"), picks("Game Version", game.path("none")),
                                      message("Game Version", july + again(game.path("none")), "Yes"), picks("Game Version", game.path("other game"))});
    check(game.chosen("Disc") == game.path("other game/disc"), "the disc folder inside is saved");
    check(game.started(), "the game starts with that disc");
}

/* the row "Load" of the main window: what it puts in the Area list, and the two windows with the Remaster's levels */
static void levels(QApplication &app)
{
    UncutGame game;
    QWidget *main = nullptr;
    const auto steam = game.path(".local/share/Steam/steamapps/common/Soul Reaver I-II/1");
    const auto area = [&] { return beside<QComboBox>(main, "Area")->currentText(); };
    const auto run = [&](const char *name, const char *opens, Steps steps)
    {
        steps.prepend([&main, opens]
                      {
                          main = window("Rewraithed Launcher");
                          if (main)
                          {
                              QTimer::singleShot(0, main, [=, &main] { press(button(main, opens), opens); });
                          }
                          return main != nullptr;
                      });
        play(name, [&] { startLauncher(app); }, steps);
    };
    /* selects the row with this text in the list, and presses a button. A heading cannot be loaded */
    const auto chooses = [](const char *title, const char *row, const char *answer, bool loads = true)
    {
        return [=]
        {
            QWidget *w = window(title);
            auto *list = w ? w->findChild<QListWidget *>() : nullptr;
            if (!list || qobject_cast<QMessageBox *>(w))
            {
                return false;
            }
            for (int i = 0; i < list->count(); i++)
            {
                if (list->item(i)->text() == row)
                {
                    list->setCurrentRow(i);
                }
            }
            check(list->currentItem() && list->currentItem()->text() == row, row);
            check(button(w, "Load")->isEnabled() == loads, qPrintable(QString("Load with the row ") + row));
            return press(button(w, answer), answer);
        };
    };
    const auto shown = [&](const QString &text)
    {
        return [&, text]
        {
            check(area() == text, qPrintable("the Area list: " + area() + ", not " + text));
            return true;
        };
    };
    const auto row = [&]
    {
        static const char *const names[] = {"Earlier Areas", "Lost Levels", "E3 Demo", "Focus Game Window"};
        QAbstractButton *last = nullptr;
        for (const char *name : names)
        {
            QAbstractButton *b = button(main, name);
            check(b && (!last || b->x() >= last->x() + last->width()), name);
            check(b && b->fontMetrics().horizontalAdvance(name) + 4 <= b->width(), qPrintable(QString("the text fits: ") + name));
            last = b;
        }
        return true;
    };
    const QString remaster = "Soul Reaver 1 & 2 Remastered wasn't found in Steam's libraries. The E3 demo's levels come from its files.\n\n"
        "Choose the folder it is installed in (Soul Reaver I-II)?";
    const QString none = "Default (from the disc)";

    game.writeIni("");
    run("no Remaster for the demo", "E3 Demo", {row, message("Load E3 Demo", remaster, "No"), shown(none)});

    QDir().mkpath(steam + "/AREA");
    write(steam + "/TEXTURES.BIG", "");
    run("a Remaster without the demo", "E3 Demo",
        {message("Load E3 Demo", "The E3 demo's levels couldn't be converted.\n\nThis Remaster doesn't have the E3 demo's levels (its folder "
                 "AREA_E3).", "OK"), shown(none)});

    const auto demo = [&](int version) { write(game.path("e3/index.txt"), "version " + QByteArray::number(version) + "\nformat 1\n"); };
    QDir(game.folder.path()).mkdir("e3");
    int version = 1;
    for (demo(version); !e3_levels_ready() && version < 1000; demo(version))
    {
        version++;
    }
    run("Cancel", "E3 Demo", {chooses("Load E3 Demo", "      Hub", "Cancel"), shown(none)});
    run("a heading", "E3 Demo", {chooses("Load E3 Demo", "Stone Glyph", "Cancel", false), shown(none)});
    run("a level of the demo", "E3 Demo",
        {chooses("Load E3 Demo", "      Water Forge", "Load"), shown("E3 Demo: Water Forge"), [&] { return press(button(main, "Play"), "Play"); }});
    check(game.started() && game.chosen("EarlierAreas") == "e3" && game.chosen("Area") == "aluka13", "the game starts there");
    run("the same one the next time", "E3 Demo", {[&]
                                                  {
                                                      QWidget *w = window("Load E3 Demo");
                                                      auto *list = w ? w->findChild<QListWidget *>() : nullptr;
                                                      check(!list || (list->currentItem() && list->currentItem()->text() == "      Water Forge"), "it is selected");
                                                      return list && press(button(w, "Cancel"), "Cancel");
                                                  },
                                                  shown("E3 Demo: Water Forge")});

    game.readyLostLevels();
    run("a Lost Level in its place", "Lost Levels",
        {chooses("Load Lost Levels", "      Main Chamber", "Load"), shown("Lost Levels: Main Chamber"), [&] { return press(button(main, "Play"), "Play"); }});
    check(game.started() && game.chosen("EarlierAreas") == "lost" && game.chosen("Area") == "undrct1", "the game starts in the Undercity");

    QDir(steam).removeRecursively();
    demo(version + 1);
    run("another version's conversion", "E3 Demo", {message("Load E3 Demo", remaster, "No"), shown("Lost Levels: Main Chamber")});
}

/* the free space of each drive: win32.c takes this function, not libc's */
static unsigned long long freeSpace = 1ull << 40;
extern "C" int statvfs(const char *, struct statvfs *disk) noexcept
{
    *disk = {};
    disk->f_frsize = 1;
    disk->f_bavail = freeSpace;
    return 0;
}

/* The button of the level editor, with a small script in place of Blender. Its archive is larger than one piece. */
static void editor(QApplication &app)
{
    static const int PIECE = 16 << 20;
    static const char *const open = "Open Rewraithed Editor";
    static const char *const cut = "Could not download Blender. The next try goes on from here.";
    const EditorBlender real = editor_blender;
    const QString file = "blender-9.9.9-test.tar";
    const QByteArray name = file.toUtf8();
    QByteArray noise(PIECE + 1000000, 0);
    QTemporaryDir made;
    QRandomGenerator(1).fillRange(reinterpret_cast<quint32 *>(noise.data()), noise.size() / 4);

    /* status: the exit code of "blender --version". A start writes its arguments and folders into "started". */
    const auto archive = [&](int status)
    {
        const QString top = made.path() + "/blender-9.9.9-test";
        QDir().mkpath(top + "/lib");
        write(top + "/lib/noise", noise);
        write(top + "/blender",
              "#!/bin/sh\nup=${0%/*}/..\n[ \"$1\" = --version ] && { ls \"$up\" > \"$up/before\"; exit " + QByteArray::number(status) +
                  "; }\nprintf '%s\\n' \"$*\" \"$BLENDER_SYSTEM_SCRIPTS\" \"$BLENDER_USER_RESOURCES\" \"$REWRAITHED_GAME\" > \"$up/part\"\n"
                  "mv \"$up/part\" \"$up/started\"\n");
        QFile::setPermissions(top + "/blender", QFile::Permissions(0x7755));
        check(QProcess::execute("bsdtar", {"-C", made.path(), "-cf", made.path() + "/tar", "blender-9.9.9-test"}) == 0, "bsdtar");
        return read(made.path() + "/tar");
    };
    const QByteArray good = archive(0), sick = archive(1);
    QByteArray sum;
    const auto pin = [&](const QByteArray &bytes)
    {
        sum = sha256(bytes);
        editor_blender = {"9.9.9", name.constData(), (DWORD)bytes.size(), sum.constData()};
    };
    const auto megabytes = [](const QByteArray &bytes) { return QString::number(bytes.size() / 1000000) + " MB"; };
    /* the question. offer: what it says about the download. gone: the folder that has no Blender any more. */
    const auto question = [](const QString &offer, const char *answer, const QString &gone = QString())
    {
        return std::function<bool()>([=]
                                     {
                                         QWidget *w = window("Rewraithed Editor");
                                         if (!w || !button(w, answer))
                                         {
                                             return false;
                                         }
                                         QMap<int, QString> texts;
                                         QString folder;
                                         for (auto *l : w->findChildren<QLabel *>())
                                         {
                                             texts[l->y()] = l->text();
                                             /* a long path is cut in the middle */
                                             folder = l->text().startsWith('/') ? l->fontMetrics().elidedText(gone, Qt::ElideMiddle, l->width()) : folder;
                                         }
                                         const QString all = QStringList(texts.values()).join("\n");
                                         const QString text = (gone.isEmpty() ? "" : "Your Blender is no longer in this folder:\n" + folder + "\n") +
                                             "Rewraithed Editor runs on Blender, which is free software (GNU GPL).\n\n" + offer +
                                             "\n\nIf you have Blender 5.0 or newer, the editor can use it. Your own settings in Blender stay as they are.";
                                         check(all == text, qPrintable("the question: " + all + "\nis not: " + text));
                                         QTimer::singleShot(0, w, [=] { button(w, answer)->click(); });
                                         return true;
                                     });
    };
    const QString offer = "The download is Blender 9.9.9 from blender.org. It is %1, and needs 2 GB of free space. It goes into the folder \"editor\" beside the game. You can play meanwhile.";
    const auto ask = [&](const char *answer) { return question(offer.arg(megabytes(good)), answer); };
    const auto says = [](const QString &text) { return message("Rewraithed Editor", text, "Ok"); };
    const auto main = [] { return window("Rewraithed Launcher"); };
    const auto shows = [&](const QString &text)
    {
        return std::function<bool()>([=]
                                     {
                                         /* a player can press it, but for "Installing..." and "Stopping..." */
                                         QAbstractButton *b = main() ? button(main(), qPrintable(text)) : nullptr;
                                         return b && b->isEnabled() != text.endsWith("...");
                                     });
    };
    const auto clicks = [&](const QString &text)
    {
        return std::function<bool()>([=]
                                     {
                                         QAbstractButton *b = main() ? button(main(), qPrintable(text)) : nullptr;
                                         if (b && b->isEnabled())
                                         {
                                             QTimer::singleShot(0, b, [=] { b->click(); });
                                             return true;
                                         }
                                         return false;
                                     });
    };
    const auto run = [&](const char *what, const Steps &steps, bool closes = true) { play(what, [&] { startLauncher(app); }, steps, closes); };
    const auto serve = [&](const QByteArray &bytes)
    {
        clearAnswers();
        answer(file, bytes);
    };

    {
        UncutGame game;
        const auto in = [&](const QString &path) { return game.path("editor/" + path); };
        const auto has = [&](const QString &path) { return QFile::exists(in(path)); };
        const auto entries = [&] { return QDir(in("")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).join(" "); };
        const auto started = [&](const char *what)
        {
            return std::function<bool()>([&, what]
                                         {
                                             if (!has("started"))
                                             {
                                                 return false;
                                             }
                                             check(read(in("started")) == "--app-template rewraithed\n" + QFile::encodeName(in("scripts")) + "\n" +
                                                       QFile::encodeName(in("user")) + "\n" + QFile::encodeName(game.folder.path()) + "\n", what);
                                             return QFile::remove(in("started"));
                                         });
        };

        game.writeIni("");
        pin(good);
        serve(good);
        run("no", {clicks(open), ask("Cancel"), shows(open)});
        check(requests().isEmpty() && !has(""), "No downloads nothing");

        freeSpace = 1999999999;
        run("no space", {clicks(open), ask("Download Blender"), says("Rewraithed Editor needs 2 GB of free space on the drive of the game."), shows(open)});
        check(requests().isEmpty() && !has(""), "no space: nothing is downloaded");

        /* the connection ends in the second piece, then the next try gets only that one */
        freeSpace = 2000000000;
        QDir().mkpath(in("blender-1.0/lib"));
        QDir().mkpath(in("user"));
        write(in("blender-1.0/blender"), "old");
        write(in("blender-1.0.zip"), "old");
        write(in("user/mine"), "mine");
        serve(good.left(PIECE + 1000));
        run("a cut download", {clicks(open), ask("Download Blender"), says(cut), shows(open)});
        check(QFileInfo(in(file)).size() == PIECE, "the first piece stays");
        serve(good);
        freeSpace -= PIECE;
        run("it goes on", {clicks(open), ask("Download Blender"), shows("Installing..."), started("the first start"), shows(open)});
        freeSpace = 1ull << 40;
        check(read(answers + "/ranges") == QByteArray::number(PIECE) + "-" + QByteArray::number(good.size() - 1) + "\n", "only the second piece");
        check(read(in("before")).contains("blender-1.0\n"), "the old version stays until the new one starts");
        QFile::remove(in("before"));
        check(entries() == "blender-9.9.9 scripts user", qPrintable("what is left: " + entries()));
        check(read(in("user/mine")) == "mine", "Blender's settings stay");
        check(read(in("blender-9.9.9/lib/noise")) == noise, "Blender's files");
        for (const char *part : {"addons/rewraithed_viewer.py", "addons/rewraithed_editor.py", "viewer/scene.py", "leveldump/level.py", "LICENSE",
                                 "startup/bl_app_templates_system/rewraithed/__init__.py", "startup/bl_app_templates_system/rewraithed/splash.png"})
        {
            check(QFileInfo(in(QString("scripts/") + part)).size() > 0, part);
        }
        check(has("scripts/startup/bl_app_templates_system/rewraithed/userpref.blend"), "Blender keeps the editor's own settings");

        /* the next start: at once, with the add-ons of this launcher */
        clearAnswers();
        write(in("scripts/addons/rewraithed_viewer.py"), "older");
        write(in("scripts/addons/gone.py"), "older");
        run("the second start", {clicks(open), started("the second start")});
        check(requests().isEmpty(), "no download for the second start");
        check(read(in("scripts/addons/rewraithed_viewer.py")).size() > 1000 && !has("scripts/addons/gone.py"), "the add-ons are written again");
    }

    /* What stops an install. An older version stays, and so does the archive if it is the right one. */
    const QByteArray small = good.left(1000);
    QByteArray changed = good;
    changed[PIECE] = changed[PIECE] ^ 1;
    const struct
    {
        const char *what;
        QByteArray file, pinned;
        const char *extra, *text;
        bool stays;
    } rows[] = {
        {"a changed file", changed, good, "", "The download was damaged, so it was deleted. Try again.", false},
        {"a server without parts", small, small, ".whole", cut, false},
        {"no file", "", good, "", cut, false},
        {"no archive", noise, noise, "", "Blender could not be unpacked. Is the disk full?", true},
        {"it does not start", sick, sick, "", "Blender does not start on this system.", true},
    };
    for (const auto &row : rows)
    {
        UncutGame game;
        const QString folder = game.path("editor");
        game.writeIni("");
        QDir().mkpath(folder + "/blender-1.0");
        pin(row.pinned);
        serve(row.file);
        if (row.file.isEmpty())
        {
            noAnswer(file);
        }
        if (*row.extra)
        {
            answer(file + row.extra, "1");
        }
        run(row.what, {clicks(open), question(offer.arg(megabytes(row.pinned)), "Download Blender"),
                       says(row.text), shows(open)});
        QStringList left = QDir(folder).entryList(QDir::AllEntries | QDir::NoDotAndDotDot);
        left.removeAll("before");
        check(left == (row.stays ? QStringList{"blender-1.0", file} : QStringList{"blender-1.0"}), qPrintable(QString(row.what) + ": what is left: " + left.join(" ")));
    }
    pin(good);

    {
        UncutGame game;
        game.writeIni("");
        write(game.path("editor"), "a file");
        serve(good);
        run("no folder", {clicks(open), ask("Download Blender"), says("Could not write to the folder \"editor\" beside the game. Is the disk full?"), shows(open)});
    }

    /* Cancel keeps the pieces on disk. Play leaves the launcher open, and the editor does not open over the game. */
    {
        UncutGame game;
        const QString program = game.path("editor/blender-9.9.9/blender");
        const auto entries = [&] { return QDir(game.path("editor")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot).join(" "); };
        game.writeIni("");
        serve(good);
        const QString cancel = "Cancel (1 / " + megabytes(good) + ")";
        /* the button changes after each 256 KB: 1.4 million bytes are well after the first megabyte */
        answer(file + ".hang", "1400000");
        run("close meanwhile", {clicks(open), ask("Download Blender"), shows(cancel)});
        noAnswer(file + ".hang");
        check(entries().isEmpty(), "the launcher ends during a download");

        answer(file + ".hang", "1400000");
        QFile::remove(answers + "/waits");
        run("cancel", {clicks(open), ask("Download Blender"), shows(cancel), [] { return QFile::exists(answers + "/waits"); }, clicks(cancel), shows("Stopping..."),
                       [&] { return noAnswer(file + ".hang"); }, shows(open)});
        check(entries().isEmpty(), "Cancel stops it");

        answer(file + ".hang", "1400000");
        run("play meanwhile", {clicks(open), ask("Download Blender"), shows(cancel), clicks("Play"),
                               [&] { return game.started() && noAnswer(file + ".hang"); }, shows(open),
                               [&, n = 0]() mutable
                               {
                                   check(!QFile::exists(game.path("editor/started")), "the editor does not open over the game");
                                   return ++n == 100;
                               }});
        check(QFile::exists(program), "it is installed meanwhile");
        run("play closes the launcher", {clicks("Play"), [&] { return game.started(); }}, false);
    }

    /* The player's own Blender */
    static const char *const mine = "I Have Blender...";
    static const char *const checking = "Cancel (checking Blender)";
    const auto picksOwn = [](const QString &folder) { return picks("Choose the folder that has the program \"blender\"", folder); };
    const auto wrong = [](const QString &folder, const char *answer)
    {
        return message("Rewraithed Editor", "Rewraithed Editor does not start with the files in this folder:\n" + folder +
            "\n\nIt needs the folder that has the program \"blender\", version 5.0 or newer.\n\nDo you want to choose another folder?", answer);
    };
    const auto old = [](const QString &folder, const char *version, const char *answer)
    {
        return message("Rewraithed Editor", QString("This is Blender %1. Rewraithed Editor needs Blender 5.0 or newer:\n").arg(version) + folder +
            "\n\nDo you want to choose another folder?", answer);
    };
    /* A Blender with this exit code for the check. Its arguments go to "checked", or to "started" for the editor.
     * While there is a file "hang" in its folder, the check does not end, but for the 10 seconds after a failed test. */
    const auto player = [](const UncutGame &game, const QString &name, int code)
    {
        const QString folder = game.path(name);
        QDir().mkpath(folder);
        write(folder + "/blender",
              "#!/bin/sh\ncase \"$*\" in *check*) to=checked;; *) to=started;; esac\n"
              "printf '%s\\n' \"${0%/*}\" \"$*\" \"$BLENDER_SYSTEM_SCRIPTS\" \"$BLENDER_USER_RESOURCES\" \"$REWRAITHED_GAME\" > \"$REWRAITHED_GAME/part\"\n"
              "mv \"$REWRAITHED_GAME/part\" \"$REWRAITHED_GAME/editor/$to\"\n"
              "[ $to = checked ] || exit 0\nn=0\nwhile [ -e \"${0%/*}/hang\" ] && [ $((n += 1)) -lt 500 ]; do sleep .02; done\nexit " + QByteArray::number(code) + "\n");
        QFile::setPermissions(folder + "/blender", QFile::Permissions(0x7755));
        return folder;
    };
    /* that Blender got these arguments: "checked" or "started" */
    const auto ran = [](const UncutGame &game, const char *kind, const QString &folder)
    {
        return std::function<bool()>([=, &game]
                                     {
                                         const QString file = game.path(QString("editor/") + kind), scripts = game.path("editor/scripts");
                                         if (!QFile::exists(file))
                                         {
                                             return false;
                                         }
                                         const QString arguments = "--app-template rewraithed" + (*kind == 'c' ? " -b --python-exit-code 1 -P " + scripts + "/check_editor.py" : QString());
                                         const QString is = QFile::decodeName(read(file)), wanted = QStringList{folder, arguments, scripts, game.path("editor/user"), game.folder.path(), ""}.join("\n");
                                         check(is == wanted, qPrintable(is + "is not: " + wanted));
                                         return QFile::remove(file);
                                     });
    };
    const auto clicksIn = [](const char *title, const char *text)
    {
        return std::function<bool()>([=]
                                     {
                                         QWidget *w = window(title);
                                         return w && press(button(w, text), text);
                                     });
    };
    const auto waits = [](int turns) { return std::function<bool()>([=]() mutable { return --turns < 0; }); };
    clearAnswers();

    {
        UncutGame game;
        game.writeIni("-material");
        const QString good = player(game, QString::fromUtf8("My Bl\u00e9nder & 5.3"), 53);

        run("escape", {clicks(open), [&]
                       {
                           QWidget *w = window("Rewraithed Editor");
                           if (w)
                           {
                               key(w, KEY_ESC, Qt::Key_Escape);
                           }
                           return w != nullptr;
                       }, shows(open)});
        run("Enter on Cancel", {clicks(open), [&]
                                {
                                    QWidget *w = window("Rewraithed Editor");
                                    QAbstractButton *cancel = w ? button(w, "Cancel") : nullptr;
                                    if (cancel)
                                    {
                                        cancel->setFocus();
                                        key(cancel, KEY_ENTER, Qt::Key_Return);
                                    }
                                    return cancel != nullptr;
                                }, shows(open)});
        run("no folder", {clicks(open), ask(mine), picksOwn(""), shows(open)});
        check(!QFile::exists(game.path("editor")), "no answer changes nothing");
        const QByteArray ini = read(game.path("rewraithed.ini"));
        check(ini.contains("Parameters=-material\n") && ini.contains("[Folders]\nProto="), "the player's options");

        write(good + "/hang", "");
        run("an own Blender", {clicks(open), ask(mine), picksOwn(good), shows(checking), ran(game, "checked", good),
                               [&]
                               {
                                   check(game.chosen("Blender").isEmpty(), "it is not saved before its check ends");
                                   return QFile::remove(good + "/hang");
                               }, ran(game, "started", good), shows(open)});
        check(game.chosen("Blender") == good, "it is saved");
        QByteArray others = read(game.path("rewraithed.ini"));
        others.replace("Blender=" + QFile::encodeName(good) + "\n", "");
        check(others == ini, "the other lines stay");
        run("the next start", {clicks(open), ran(game, "started", good), shows(open)});
        check(!QFile::exists(game.path("editor/checked")), "no check at the next start");

        /* it comes before a downloaded one, which stays */
        const QString downloaded = player(game, "editor/blender-9.9.9", 53);
        run("both", {clicks(open), ran(game, "started", good), shows(open)});
        check(QFile::exists(downloaded + "/blender"), "the downloaded one stays");

        /* the chosen one is gone */
        const QString there = "Blender 9.9.9 is already downloaded, and \"Download Blender\" opens it.";
        QDir(good).removeRecursively();
        run("gone, no answer", {clicks(open), question(there, "Cancel", good), shows(open)});
        check(game.chosen("Blender") == good, "the choice stays without an answer");
        freeSpace = 0;      /* no download, so it needs none */
        run("gone, with a downloaded one", {clicks(open), question(there, "Download Blender", good), ran(game, "started", downloaded), shows(open)});
        freeSpace = 1ull << 40;
        check(game.chosen("Blender").isEmpty(), "Download Blender takes the choice back");
        run("the downloaded one again", {clicks(open), ran(game, "started", downloaded), shows(open)});
        check(requests().isEmpty(), "an own Blender downloads nothing");
    }

    {
        UncutGame game;
        const QString gone = game.path("gone"), started = game.path("editor/started");
        write(game.path("rewraithed.ini"), "[Folders]\nBlender=" + QFile::encodeName(gone) + "\n");
        serve(good);
        run("gone, no downloaded one", {clicks(open), question(offer.arg(megabytes(good)), "Download Blender", gone),
                                        [&] { return QFile::exists(started); }, shows(open)});
        check(game.chosen("Blender").isEmpty(), "the download takes its place");
        clearAnswers();
    }

    /* folders without a Blender that works */
    {
        UncutGame game;
        game.writeIni("");
        const QString inside = game.path("inside");
        QDir().mkpath(inside + "/blender");
        const struct
        {
            const char *what;
            QString folder;
            const char *version;
        } rows[] = {
            {"an empty folder", game.path("none"), nullptr},
            {"a folder with that name", inside, nullptr},
            {"another program", player(game, "zero", 0), nullptr},
            {"it fails", player(game, "one", 1), nullptr},
            {"no version", player(game, "19", 19), nullptr},
            {"a signal in a script", player(game, "139", 139), nullptr},
            {"4.2", player(game, "42", 42), "4.2"},
            {"4.9", player(game, "49", 49), "4.9"},
        };
        for (const auto &row : rows)
        {
            const auto text = row.version ? old(row.folder, row.version, "No") : wrong(row.folder, "No");
            run(row.what, {clicks(open), ask(mine), picksOwn(row.folder), text, shows(open)});
            check(game.chosen("Blender").isEmpty() && !QFile::exists(game.path("editor/started")), row.what);
        }

        const QString good = player(game, "50", 50);
        run("another folder", {clicks(open), ask(mine), picksOwn(game.path("42")), old(game.path("42"), "4.2", "Yes"), picksOwn(game.path("none")),
                               wrong(game.path("none"), "Yes"), picksOwn(good), ran(game, "started", good), shows(open)});
        check(game.chosen("Blender") == good, "the third folder is saved");
    }

    /* while a check runs */
    {
        UncutGame game;
        game.writeIni("");
        const QString slow = player(game, "slow", 53), good = player(game, "good", 53);
        const auto nothing = [&](const char *what) { check(game.chosen("Blender").isEmpty() && !QFile::exists(game.path("editor/started")), what); };
        const auto ends = [&] { return QFile::remove(slow + "/hang"); };

        write(slow + "/hang", "");
        run("cancel a check", {clicks(open), ask(mine), picksOwn(slow), ran(game, "checked", slow), clicks(checking), shows(open), ends, waits(100), shows(open)});
        nothing("a cancelled check");

        write(slow + "/hang", "");
        run("a check after a cancelled one", {clicks(open), ask(mine), picksOwn(slow), ran(game, "checked", slow), clicks(checking), clicks(open), ask(mine),
                                              picksOwn(good), ran(game, "checked", good), ran(game, "started", good), ends, waits(100), shows(open)});
        check(game.chosen("Blender") == good && !QFile::exists(game.path("editor/started")), "only the second one opens");

        game.writeIni("");
        write(slow + "/hang", "");
        run("the launcher closes", {clicks(open), ask(mine), picksOwn(slow), ran(game, "checked", slow)});
        run("the next launcher", {shows(open), ends, waits(100), shows(open)});
        nothing("the launcher closed during a check");

        write(slow + "/hang", "");
        run("play during a check", {clicks(open), ask(mine), picksOwn(slow), ran(game, "checked", slow), clicks("Play"), [&] { return game.started() && ends(); },
                                    shows(open), waits(100), shows(open)});
        check(!QFile::exists(game.path("editor/started")), "the editor does not open over the game");
        check(game.chosen("Blender") == slow, "the choice is saved during a game");

        /* another window is open at the end of the check: the message and the picker have no owner */
        game.writeIni("");
        const QString bad = player(game, "bad", 1);
        write(bad + "/hang", "");
        run("behind a window", {clicks(open), ask(mine), picksOwn(bad), ran(game, "checked", bad), clicks("QoLs"),
                                [&] { return window("QoLs") && QFile::remove(bad + "/hang"); }, wrong(bad, "Yes"), picksOwn(good), ran(game, "checked", good), ran(game, "started", good),
                                clicksIn("QoLs", "Cancel"), shows(open)});
        check(game.chosen("Blender") == good, "the choice behind a window");

        /* OK in a window that opened before the check ended */
        for (const char *title : {"Keyboard and Mouse", "Joystick"})
        {
            game.writeIni("");
            write(slow + "/hang", "");
            run(title, {clicks(open), ask(mine), picksOwn(slow), ran(game, "checked", slow), clicks(title), [&] { return window(title) && ends(); },
                        ran(game, "started", slow), clicksIn(title, "OK"), shows(open)});
            check(game.chosen("Blender") == slow, qPrintable(QString("OK keeps the choice: ") + title));
        }
    }
    editor_blender = real;
    clearAnswers();
}

/* a redirect: only for a download, and only to HTTPS */
static void redirects()
{
    static const struct
    {
        const char *name;
        const wchar_t *verb;
        const char *to;
        DWORD status;
        bool gets;
    } rows[] = {
        {"GET to HTTPS", L"GET", "https://other.example/b", 200, true},
        {"GET to HTTP", L"GET", "http://other.example/b", 0, false},
        {"POST", L"POST", "https://other.example/b", 302, false},
    };
    for (const auto &row : rows)
    {
        clearAnswers();
        answer("a.redirect", row.to);
        answer("b", "b");
        HINTERNET session = WinHttpOpen(L"test", 0, nullptr, nullptr, 0);
        HINTERNET connect = WinHttpConnect(session, L"first.example", 443, 0);
        HINTERNET request = WinHttpOpenRequest(connect, row.verb, L"/a", nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE);
        DWORD status = 0, size = sizeof(status);
        char password[] = "password";
        WinHttpSendRequest(request, nullptr, 0, password, 8, 8, 0);
        const bool got = WinHttpReceiveResponse(request, nullptr);
        WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE, nullptr, &status, &size, nullptr);
        check(got == (row.status != 0) && status == row.status, row.name);
        check(requests().contains("other.example") == row.gets, row.name);
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(connect);
        WinHttpCloseHandle(session);
    }
}

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QTemporaryDir folder;
    answers = folder.path();
    qputenv("CURL_ANSWERS", QFile::encodeName(answers));
    QDesktopServices::setUrlHandler("https", &browser, "open");
    WNDCLASSW wc = {};
    wc.lpfnWndProc = DefWindowProcW;
    wc.lpszClassName = L"Owner";
    RegisterClassW(&wc);
    owner = CreateWindowExW(0, L"Owner", L"", 0, 0, 0, 100, 100, nullptr, nullptr, nullptr, nullptr);

    qputenv("APPDIR", QFile::encodeName(QCoreApplication::applicationDirPath()));
    if (argc > 1)       /* "test_launcher editor" or "test_launcher levels": only this part, for its mutations */
    {
        update_build = "";
        *argv[1] == 'l' ? levels(app) : editor(app);
        return failures != 0;
    }
    findGame();
    redirects();
    const QByteArray image = QFile::encodeName(QCoreApplication::applicationDirPath() + "/x");
    qputenv("APPIMAGE", image);
    states();
    picker();
    choices();
    installUpdate();
    qputenv("APPIMAGE", image);
    alert(app);

    clearAnswers();
    update_build = "";
    uncut(app);
    levels(app);
    editor(app);
    qputenv("APPIMAGE", image);
    QFile file(iniPath());
    if (!file.open(QIODevice::WriteOnly))
    {
        return 2;
    }
    file.write("[Display]\nVSync=Yes\nFireReaverLight=Yes\n[Game]\nGameVersion=July14\nParameters=-uncut\n");
    file.close();

    QTimer::singleShot(20, &app, drive);
    startLauncher(app);
    check(step == 3, "closed by the test");
    file.remove();
    dayNight();
    hints();
    subtitles();
    voices();
    buttonIcons();
    controls();     /* last, as startLauncher lets the windows read the keys */
    return failures != 0;
}

#include "launcher.moc"
