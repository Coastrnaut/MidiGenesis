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
    int total = 0;
};
// `going` comes from the runner itself (ai::factory::RunControl), the rest from the run folder.
BatchLeft batchLeft(const std::filesystem::path& run, int going);

QString batchStartedText(int going);  // "8 songs have already started; they finish first and can still cost."

enum class BatchCloseAnswer { Back, KeepGoing, StopAfterCurrent };
// Enter and Esc mean Back. wholeProgram: without "Keep going"; more than one batch may be running then.
BatchCloseAnswer askBatchClose(QWidget* parent, const std::vector<BatchLeft>& batches, bool wholeProgram);

}  // namespace mg::gui
