#pragma once
// MG-4852: Stop and Pause of a factory window. A request holds in this object first (the runner looks at it before every song, see
// ai::factory::RunControl) and is written into the run folder second, for other programs and the next start. So a folder that
// refuses the file never lets a further song go out. Both factory windows use this one class.
#include <QString>

#include <filesystem>
#include <functional>
#include <memory>

#include "midigenesis/ai/factory.h"

namespace mg::gui {

class FactoryRunHold {
public:
    using FlagFile = std::function<Status(const std::filesystem::path& run, const std::string& name, bool on)>;

    // A request belongs to its run folder and lives as long as the program: another folder in between, or another window on the same
    // folder, never loses it. Only clear() ends it.
    void useFolder(const std::filesystem::path& run);
    // For RunOptions::control.
    std::shared_ptr<ai::factory::RunControl> control() const;

    // Asks. The request holds before `held` is called (the window says so there), and only then the file is written; the result
    // says whether it could be.
    Status askStop(const std::function<void()>& held = {});
    Status askPause(const std::function<void()>& held = {});
    // Pause in memory alone: several batches are held first, and then their files are written with askPause().
    // The end of a Windows session asks for it, not the person, and the window says so (ruling 325).
    void holdPause() { asked_->control.pause = asked_->sessionEnd = true; }
    bool pausedBySessionEnd() const { return asked_->sessionEnd && pauseAsked() && !stopAsked(); }
    // "Windows was closing, so the batch was paused. Press Resume to go on." button: its name in the window.
    static QString sessionEndText(const QString& button);
    // Resume: the PAUSE file goes, with `stopToo` the STOP file as well. The requests end only when every file is gone.
    Status clear(bool stopToo);

    bool stopAsked() const { return asked_->control.stop; }
    bool pauseAsked() const { return asked_->control.pause; }
    // What a running batch still waits for after Stop or Pause: how many songs, and that they can still cost.
    QString waitsFor() const;
    // Why the file of a request that still holds could not be written, as a sentence for the window ("" when it was).
    QString note() const;
    // factory.stop_asked or factory.pause_asked; factory.stop_file or factory.pause_file when the file was written.
    const char* heldCode() const;

    // Tests: a folder that refuses the file. Default: ai::factory::setFlag.
    void setFlagFile(FlagFile write) { write_ = std::move(write); }

private:
    Status write(const char* name, bool on) const;

    std::filesystem::path run_;
    struct Asked {
        ai::factory::RunControl control;
        QString stopNote, pauseNote;
        bool sessionEnd = false;
    };
    static std::shared_ptr<Asked> askedFor(const std::filesystem::path& run);
    std::shared_ptr<Asked> asked_ = std::make_shared<Asked>();
    FlagFile write_;
};

}  // namespace mg::gui
