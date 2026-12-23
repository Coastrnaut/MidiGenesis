#pragma once
// MG-4370: the edits that a song refused, or that could not be saved, kept in a file until they are stored or the person
// discards them. Contract: specs/4370-mg-4370-unsaved-edit-survives-the-end-of-the-session/contracts/kept-edits.md.
// One file "<folder>/kept-edits/<id>.json" for the edits one session could not save: the newest state of the music, the
// names of the edits and the version they were made on. It holds no path, key or AI request, and nothing is sent.
// Part of mg_core: no Qt, no network.
#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::ws {

inline constexpr const char* kKeptEditSchema = "mg.ws.kept_edit/1";
inline constexpr const char* kKeptEditsFolder = "kept-edits";
inline constexpr std::size_t kMaxKeptEditSteps = 1000;
inline constexpr std::size_t kMaxKeptEditStepBytes = 200;
inline constexpr std::size_t kMaxKeptEditReasonBytes = 2000;

struct KeptEdit {
    std::string id;         // 16 lower-case hex characters; empty: writeKeptEdit gives one
    bool refused = true;    // false: the save failed (state "not_stored_yet")
    UtcTime created;        // when it was kept first
    std::string workspace;  // the song it belongs to
    std::string branch;     // branch id
    std::string baseRevision;  // the version the first of the edits was made on
    std::string reasonCode;
    std::string reasonWords;
    std::vector<std::string> steps;  // names of the edits, oldest first
    std::size_t stepsLeftOut = 0;    // the oldest names, when there were more than kMaxKeptEditSteps
    Composition song;
};

struct KeptEdits {
    std::vector<KeptEdit> edits;          // of the asked song, oldest first
    std::vector<std::string> unreadable;  // file names; the files stay where they are
};

// Writes the file at once (all or nothing), over an earlier one with the same id. Names and reason are cut to their
// limits. A file name in the reason's words is not kept: the words are then "the save failed".
// Errors: ws.kept.write.
Status writeKeptEdit(const std::string& folder, KeptEdit& edit);

// The kept edits of the song `workspace` in `folder`; those of other songs are passed over. Writes nothing. A folder that
// isn't there has none.
KeptEdits readKeptEdits(const std::string& folder, std::string_view workspace);

// A file that is gone already is no error. Errors: ws.kept.remove.
Status removeKeptEdit(const std::string& folder, std::string_view id);

// "Move note; Change chord (+3 more)": for the question and for a version's label.
std::string keptEditNames(const KeptEdit& edit);

}  // namespace mg::ws
