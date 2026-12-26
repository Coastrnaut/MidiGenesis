// MG-4852: see factory_run_hold.h.
#include "factory_run_hold.h"

#include <QCoreApplication>

namespace mg::gui {

namespace fac = mg::ai::factory;

namespace {
QString noteOf(const Status& s) {
    if (s.ok()) return QString();
    return QCoreApplication::translate("mg::gui::FactoryRunHold", "It holds in this window only: %1. Another program doesn't see it.")
        .arg(QString::fromStdString(s.error().message));
}
}  // namespace

void FactoryRunHold::useFolder(const std::filesystem::path& run) {
    if (run == run_) return;
    run_ = run;
    control_ = std::make_shared<fac::RunControl>();  // a runner of the folder before keeps its own
    stopNote_.clear();
    pauseNote_.clear();
}

Status FactoryRunHold::write(const char* name, bool on) const { return write_ ? write_(run_, name, on) : fac::setFlag(run_, name, on); }

Status FactoryRunHold::askStop() {
    control_->stop = true;  // before the file: nothing the disk does can delay it
    const Status s = write("STOP", true);
    stopNote_ = noteOf(s);
    return s;
}

Status FactoryRunHold::askPause() {
    control_->pause = true;
    const Status s = write("PAUSE", true);
    pauseNote_ = noteOf(s);
    return s;
}

Status FactoryRunHold::clear(bool stopToo) {
    if (auto s = write("PAUSE", false); !s.ok()) return s;
    if (stopToo)
        if (auto s = write("STOP", false); !s.ok()) return s;
    control_->pause = false;
    pauseNote_.clear();
    if (stopToo) {
        control_->stop = false;
        stopNote_.clear();
    }
    return okStatus();
}

QString FactoryRunHold::waitsFor() const {
    const int n = control_->going;
    if (n <= 0) return QCoreApplication::translate("mg::gui::FactoryRunHold", "No song is under way.");
    if (n == 1) return QCoreApplication::translate("mg::gui::FactoryRunHold", "It waits for 1 song that has already started; this song can still cost.");
    return QCoreApplication::translate("mg::gui::FactoryRunHold", "It waits for %1 songs that have already started; these can still cost.").arg(n);
}

QString FactoryRunHold::note() const { return stopAsked() ? stopNote_ : pauseAsked() ? pauseNote_ : QString(); }

}  // namespace mg::gui
