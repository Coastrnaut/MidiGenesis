#include <QApplication>

#include "studio_start.h"
#include "midigenesis/core/jobs.h"

int main(int argc, char** argv) {
    QApplication app(argc, argv);
    mg::jobs::registerUiThread();  // MG-547: the transport refuses and generation is recorded on this thread
    QApplication::setApplicationName("MidiGenesis Studio");
    QApplication::setOrganizationName("MidiGenesis");
    QApplication::setApplicationVersion(MIDIGENESIS_VERSION);
    return mg::gui::runStudio(app, QApplication::arguments());
}
