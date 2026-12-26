#include <QAction>
#include <QApplication>
#include <QDebug>
#include <QMenu>
#include <QTimer>

#include "ConfigManager.h"
#include "Engine.h"
#include "GuiApplication.h"
#include "InstrumentTrack.h"
#include "MainWindow.h"
#include "MidiClip.h"
#include "Note.h"
#include "PianoRoll.h"
#include "Song.h"

using namespace lmms;
using namespace lmms::gui;

static QAction* findAction(const QString& name)
{
    auto* window = getGUI()->mainWindow();
    for (auto* menu : window->findChildren<QMenu*>())
    {
        for (auto* action : menu->actions())
        {
            if (action->data().toString() == name) { return action; }
        }
    }
    return nullptr;
}

static int check()
{
    auto* window = getGUI()->mainWindow();
    auto* roll = getGUI()->pianoRoll();
    auto* track = new InstrumentTrack(Engine::getSong());
    auto* clip = new MidiClip(track);
    auto* ghost = new MidiClip(track);
    clip->setName("Piano roll labels");
    for (int key : {60, 61, 63, 65, 66, 68, 70, 72})
    {
        const int offset = (key - 60) * 6;
        auto* note = clip->addNote(Note(32, offset, key), false);
        note->setSelected(key == 66);
        ghost->addNote(Note(32, offset + 42, key), false);
        clip->addNote(Note(9, offset + 96, key), false);
    }
    roll->parentWidget()->resize(850, 565);
    roll->setCurrentMidiClip(clip);
    roll->setGhostMidiClip(ghost);
    roll->parentWidget()->show();
    roll->show();
    QApplication::processEvents();
    auto* editor = roll->findChild<PianoRoll*>();
    if (!editor) { return 2; }
    bool recording = false;
    if (!QMetaObject::invokeMethod(editor, "toggleStepRecording", Q_RETURN_ARG(bool, recording))
        || !recording) { return 11; }
    Note preview(48, 0, 70);
    if (!QMetaObject::invokeMethod(editor, "startRecordNote", Q_ARG(lmms::Note, preview))) { return 12; }
    QMetaObject::invokeMethod(window, "updateViewMenu");
    QMenu* view = nullptr;
    for (auto* menu : window->findChildren<QMenu*>())
    {
        if (menu->actions().contains(findAction("printnotelabels"))) { view = menu; break; }
    }
    if (!view) { return 13; }
    auto capture = [&](const QString& variant) {
        view->popup(QPoint(30, 30));
        QApplication::processEvents();
        const bool saved = view->grab().save("view-" + variant + ".png");
        view->hide();
        QApplication::processEvents();
        return saved && editor->grab().save("notes-" + variant + ".png");
    };
    if (!capture("off")) { return 14; }
    const auto blank = editor->grab().toImage();
    auto* labels = findAction("printnotelabels");
    auto* sharp = findAction("sharponlynotelabels");
    if (!labels || labels->isChecked() || (sharp && sharp->isEnabled())) { return 3; }
    labels->trigger();
    if (!ConfigManager::inst()->value("ui", "printnotelabels").toInt()) { return 4; }
    if (!capture("both")) { return 5; }
    const auto normal = editor->grab().toImage();
    sharp = findAction("sharponlynotelabels");
    if (!sharp) { return 1; }
    if (sharp->isChecked() || !sharp->isEnabled()) { return 6; }
    sharp->trigger();
    if (!ConfigManager::inst()->value("ui", "sharponlynotelabels").toInt()) { return 7; }
    if (!capture("sharps") || editor->grab().toImage() == normal) { return 8; }
    sharp = findAction("sharponlynotelabels");
    if (!sharp || !sharp->isChecked()) { return 9; }
    const auto compact = editor->grab().toImage();
    findAction("printnotelabels")->trigger();
    if (!capture("hidden") || editor->grab().toImage() != blank) { return 15; }
    sharp = findAction("sharponlynotelabels");
    if (!sharp || sharp->isEnabled() || !sharp->isChecked()) { return 16; }
    findAction("printnotelabels")->trigger();
    QMetaObject::invokeMethod(window, "updateViewMenu");
    if (editor->grab().toImage() != compact) { return 17; }
    findAction("sharponlynotelabels")->trigger();
    if (editor->grab().toImage() != normal) { return 10; }
    return 0;
}

static void runCheck()
{
    if (qEnvironmentVariableIsSet("LMMS_TEST_LABELS"))
    {
        QTimer::singleShot(1500, [] {
            bool ready = false;
            for (auto* widget : QApplication::topLevelWidgets())
            {
                if (widget->isVisible() && qobject_cast<MainWindow*>(widget)) { ready = true; }
            }
            if (!ready)
            {
                runCheck();
                return;
            }
            auto result = check();
            qInfo() << "Piano roll check:" << result;
            std::_Exit(result);
        });
    }
}
Q_COREAPP_STARTUP_FUNCTION(runCheck)
