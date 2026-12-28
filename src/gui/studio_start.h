// MG-5234: how the studio program starts. main.cpp makes the application object and calls runStudio, and so does
// tests/gui/test_studio_own_profile.cpp, so that the test runs the program's own start.
#pragma once

#include <QString>
#include <QStringList>
#include <functional>

class QApplication;

namespace mg::gui {

class MainWindow;

struct StudioStartHooks {
    std::function<void(MainWindow&)> opened;  // the window is there, before the event loop runs
    // The start was refused, with the text of the error output; in place of the message box, if one is due.
    std::function<void(const QString& text, bool messageBox)> refused;
};

// Runs the studio with the program's arguments (the first one is the program) and gives its exit code.
int runStudio(QApplication& app, const QStringList& arguments, const StudioStartHooks& hooks = {});

}  // namespace mg::gui
