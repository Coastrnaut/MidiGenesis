#include <QApplication>
#include <cstdio>
#include <string>
#include <vector>

#include "studio_start.h"
#include "midigenesis/core/help_request.h"
#include "midigenesis/core/jobs.h"

int main(int argc, char** argv) {
    // MG-4144: help opens no window and no song.
    std::vector<std::string> words(argv + 1, argv + argc);
    if (mg::takeHelp(words, 0)) {
        std::fputs("usage: midigenesis_studio [--workspace FOLDER] [--shell NAME] [--monitor FOLDER]\n"
                   "  --workspace FOLDER   opens a song folder; it never makes one\n"
                   "  --shell NAME         classic starts the classic studio\n"
                   "  --monitor FOLDER     shows the runs in an experiment folder; opens no song\n",
                   stdout);
        return std::fflush(stdout) == 0 ? 0 : 1;
    }
    QApplication app(argc, argv);
    mg::jobs::registerUiThread();  // MG-547: the transport refuses and generation is recorded on this thread
    QApplication::setApplicationName("MidiGenesis Studio");
    QApplication::setOrganizationName("MidiGenesis");
    QApplication::setApplicationVersion(MIDIGENESIS_VERSION);
    return mg::gui::runStudio(app, QApplication::arguments());
}
