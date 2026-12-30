#pragma once
// MG-5271: a song's plan and its project saved together: both files are new or both are as before (specs/5271-*).
// MG-5326: each leaves its earlier content as `<file>.bak`; after a failed save an older .bak is back, too (specs/5326-*).
// Two files can't be replaced in one step. So a note with the whole new project is stored beside the project first
// (`.<project file>.unfinished-save`); it goes when both files are in place. If the program is stopped in between, the next
// command that is given the two files finishes the save from it. Qt-free.
#include <chrono>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "midigenesis/core/platform.h"
#include "midigenesis/core/result.h"

namespace mg {

struct PlanProjectFiles {
    std::filesystem::path plan;
    std::filesystem::path project;
    std::string planText;
    std::string projectText;  // the project file as saveProject writes it; the old one is kept as its .bak, as there
};

// What is to be said about an earlier save of these files; empty when there is nothing to say.
struct PairNews {
    std::string code;  // mgl.pair.finished, .kept, .damaged; for reading commands .unfinished, .changed, .damaged
    std::string message;
};

// One program at a time works on a project. A command that changes a song takes it before it reads and keeps it until it has saved.
class PairLock {
public:
    // True at once when it is held for this project already. For another project the first one is let go first.
    bool take(const std::filesystem::path& project, std::chrono::milliseconds wait);
    bool createFailed() const { return createFailed_; }

private:
    std::string name_;
    std::unique_ptr<platform::NamedProcessLock> lock_;
    bool createFailed_ = false;
};

enum class PairStep { Note, Plan, Project };
struct PairOptions {
    std::function<void(PairStep)> reached = {};  // tests only: called when the note, the plan, the project is in place
    std::chrono::milliseconds lockWait{10000};   // for another program that works on the same project
    PairLock* lock = nullptr;                    // the caller's; without it one is held for the call only
    platform::SaveOptions keep = {};             // tests only: the switches of the step that gives a kept project its name
    std::function<void(const PairNews&)> say = {};  // savePlanAndProject: what it did about an earlier save, also when it then fails
    bool* planCopied = nullptr;  // savePlanAndProject: set to whether the plan's .bak is new (not for a new plan or the same text)
};

// pair.same_file: the plan would be the project, its backup or the note, or the project would be the plan's backup.
Status checkPairNames(const std::filesystem::path& plan, const std::filesystem::path& project);

// Saves both files. An unfinished save of the same project is finished first. A failure's message names the file and ends with
// what the two files hold now. Codes: pair.same_file, pair.busy, io.*, gen.not_read_only.
Status savePlanAndProject(const PlanProjectFiles& files, const PairOptions& options = {});

// For a command that will write: finishes an unfinished save of exactly these two files. An error means that they may not belong
// together; the command must not go on.
Result<PairNews> finishUnfinishedSave(const std::filesystem::path& plan, const std::filesystem::path& project, const PairOptions& options = {});

// For a command that only reads: writes nothing. projectText is set when the save was stopped between the two files; it stands
// for the project then. An error as above.
struct UnfinishedSave {
    std::optional<std::string> projectText;
    PairNews news;
};
Result<UnfinishedSave> unfinishedSave(const std::filesystem::path& plan, const std::filesystem::path& project);

// The place of the note.
std::filesystem::path unfinishedSaveFile(const std::filesystem::path& project);

}  // namespace mg
