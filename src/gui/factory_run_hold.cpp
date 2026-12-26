// MG-4852: see factory_run_hold.h.
#include "factory_run_hold.h"

#include <QCoreApplication>
#include <QDir>
#include <QHash>

#include "midigenesis/core/fs.h"

namespace mg::gui {

namespace fac = mg::ai::factory;

namespace {
// Stop can be pressed again at any time; the Pause button reads Resume once the round has ended, so its words don't ask for that.
QString noteOf(const Status& s, bool stop) {
    if (s.ok()) return QString();
    return (stop ? QCoreApplication::translate("mg::gui::FactoryRunHold",
                                               "It holds in this studio only: %1. Another program doesn't see it. Try Stop again, or keep the studio open.")
                 : QCoreApplication::translate("mg::gui::FactoryRunHold",
                                               "It holds in this studio only: %1. Another program doesn't see it. Keep the studio open until you want to go on."))
        .arg(QString::fromStdString(s.error().message));
}

// One name per folder, from the words of the path alone: a folder that is gone for a moment keeps its request.
QString nameOf(const std::filesystem::path& run) {
    const QString name = QDir::cleanPath(QDir::current().absoluteFilePath(QString::fromStdString(pathToUtf8(run))));
#if defined(_WIN32) || defined(__APPLE__)
    return name.toCaseFolded();
#else
    return name;
#endif
}
}  // namespace

// Used by the window thread only; a runner keeps its control by the shared pointer.
std::shared_ptr<FactoryRunHold::Asked> FactoryRunHold::askedFor(const std::filesystem::path& run) {
    static QHash<QString, std::shared_ptr<Asked>> all;
    auto& a = all[nameOf(run)];
    if (!a) a = std::make_shared<Asked>();
    return a;
}

std::shared_ptr<fac::RunControl> FactoryRunHold::control() const { return std::shared_ptr<fac::RunControl>(asked_, &asked_->control); }

void FactoryRunHold::useFolder(const std::filesystem::path& run) {
    run_ = run;
    asked_ = askedFor(run);
}

Status FactoryRunHold::write(const char* name, bool on) const { return write_ ? write_(run_, name, on) : fac::setFlag(run_, name, on); }

Status FactoryRunHold::askStop(const std::function<void()>& held) {
    asked_->control.stop = true;  // before the file: nothing the disk does can delay it
    asked_->stopNote.clear();
    if (held) held();
    const Status s = write("STOP", true);
    asked_->stopNote = noteOf(s, true);
    return s;
}

Status FactoryRunHold::askPause(const std::function<void()>& held) {
    asked_->control.pause = true;
    asked_->pauseNote.clear();
    if (held) held();
    const Status s = write("PAUSE", true);
    asked_->pauseNote = noteOf(s, false);
    return s;
}

Status FactoryRunHold::clear(bool stopToo) {
    if (auto s = write("PAUSE", false); !s.ok()) return s;
    if (stopToo)
        if (auto s = write("STOP", false); !s.ok()) return s;
    asked_->control.pause = false;
    asked_->pauseNote.clear();
    asked_->sessionEnd = false;
    if (stopToo) {
        asked_->control.stop = false;
        asked_->stopNote.clear();
    }
    return okStatus();
}

QString FactoryRunHold::waitsFor() const {
    const int n = asked_->control.going;
    if (n <= 0) return QCoreApplication::translate("mg::gui::FactoryRunHold", "No song is under way.");
    if (n == 1) return QCoreApplication::translate("mg::gui::FactoryRunHold", "It waits for 1 song that has already started; this song can still cost.");
    return QCoreApplication::translate("mg::gui::FactoryRunHold", "It waits for %1 songs that have already started; these can still cost.").arg(n);
}

QString FactoryRunHold::note() const { return stopAsked() ? asked_->stopNote : pauseAsked() ? asked_->pauseNote : QString(); }

QString FactoryRunHold::sessionEndText(const QString& button) {
    return QCoreApplication::translate("mg::gui::FactoryRunHold", "Windows was closing, so the batch was paused. Press %1 to go on.").arg(button);
}

const char* FactoryRunHold::heldCode() const {
    if (stopAsked()) return asked_->stopNote.isEmpty() ? "factory.stop_file" : "factory.stop_asked";
    return asked_->pauseNote.isEmpty() ? "factory.pause_file" : "factory.pause_asked";
}

}  // namespace mg::gui
