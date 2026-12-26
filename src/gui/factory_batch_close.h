#pragma once
// MG-4850 (rulings 315 and 319): the one question before a window that is making a batch of songs closes, and the numbers it names. The
// batch window, the Run page and the closing of the studio use it.
#include <QString>

#include <filesystem>
#include <vector>

class QWidget;

namespace mg::gui {

// The songs of a batch while a step of it runs.
struct BatchLeft {
    bool known = true;  // false: the run folder can't be read, `code` says why; only `going` counts then
    QString code;
    int waiting = 0;    // not started yet, sent by the step that runs
    int later = 0;      // not started yet, waiting for Release
    int going = 0;      // started and not ended; they can still cost
    int ended = 0;
    int without = 0;    // of those that ended: no song came (refused, failed, or the stored reply is gone)
    int uncertain = 0;  // of those that ended: nobody knows whether one came; it can have cost
    int total = 0;
    bool elsewhere = false;     // a live runner holds the folder; with `idle` it isn't this window's
    bool resumeFirst = false;   // Release isn't there yet: what is left of the pilot, or the end of its step, needs Resume first
    bool held = false;       // Pause was asked: what waits is not sent until Resume
    bool idle = false;       // nothing runs, whatever ended the step: what waits is not sent until Resume
    bool startsLater = false;  // it can be started again after the studio has closed (the Run page)
};
// `going` comes from the runner itself (ai::factory::RunControl), the rest from the run folder.
BatchLeft batchLeft(const std::filesystem::path& run, int going);

QString elsewhereText();  // the Run page or another program is making it
QString batchStartedText(int going);  // "8 songs have already started; they finish first and can still cost."

enum class BatchCloseAnswer { Back, KeepGoing, StopAfterCurrent };
// Enter and Esc mean Back. wholeProgram: without "Keep going"; more than one batch may be running then.
BatchCloseAnswer askBatchClose(QWidget* parent, const std::vector<BatchLeft>& batches, bool wholeProgram);
// Closing the studio while a batch is paused or waits for Release: true = close all the same. Enter and Esc mean Back.
bool askWaitingBatchClose(QWidget* parent, const BatchLeft& batch, const QString& folder);

}  // namespace mg::gui
