#pragma once
// MG-5271: a song's plan and its project saved together: both files are new or both are as before (specs/5271-*).
// Two files can't be replaced in one step. So a note with the whole new project is stored beside the project first
// (`.<project file>.unfinished-save`); it goes when both files are in place. If the program is stopped in between, the next
// command that is given the two files finishes the save from it. Qt-free.
#include <chrono>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>

#include "midigenesis/core/result.h"

namespace mg {

struct PlanProjectFiles {
    std::filesystem::path plan;
    std::filesystem::path project;
    std::string planText;
    std::string projectText;  // the project file as saveProject writes it; the old one is kept as its .bak, as there
};

enum class PairStep { Note, Plan, Project };
struct PairOptions {
    std::function<void(PairStep)> reached = {};  // tests only: called when the note, the plan, the project is in place
    std::chrono::milliseconds lockWait{10000};   // for another program that saves the same project
};

// What is to be said about an earlier save of these files; empty when there is nothing to say.
struct PairNews {
    std::string code;  // mgl.pair.finished, mgl.pair.unfinished, mgl.pair.dropped
    std::string message;
};

// Saves both files. An unfinished save of the same project is finished first. A failure's message names the file and ends with
// what the two files hold now. Codes: pair.same_file, pair.busy, io.*, gen.not_read_only.
Result<PairNews> savePlanAndProject(const PlanProjectFiles& files, const PairOptions& options = {});

// For a command that will write: finishes an unfinished save of exactly these two files.
Result<PairNews> finishUnfinishedSave(const std::filesystem::path& plan, const std::filesystem::path& project, const PairOptions& options = {});

// For a command that only reads: writes nothing. projectText is set when the save was stopped between the two files; it stands
// for the project then.
struct UnfinishedSave {
    std::optional<std::string> projectText;
    PairNews news;
};
UnfinishedSave unfinishedSave(const std::filesystem::path& plan, const std::filesystem::path& project);

// The place of the note.
std::filesystem::path unfinishedSaveFile(const std::filesystem::path& project);

}  // namespace mg
