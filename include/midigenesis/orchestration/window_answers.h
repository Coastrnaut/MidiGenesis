// What the full-song record says about the answers of one window:
//   MG-3818  compareRepair: what a repaired answer did to the notes of the rejected answer that no issue named
//   MG-3819  WindowToolNotes: which notes of the accepted answer came from a generator run, which from another tool call and
//            which only from the answer
// Notes are only read here. The results hold numbers, field names and tool names, never track names or model text.
#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "midigenesis/ai/toolloop.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/result_ingestion.h"

namespace mg::orch {

// One entry of the rejected answer's patch: "added note", "removed note" or "changed note" and its number from 0.
struct AnswerEntry {
    std::string kind;
    std::size_t number = 0;
    std::vector<std::string> fields;  // changed entries only: the fields that differ
    bool operator==(const AnswerEntry&) const = default;
};
struct RepairComparison {
    std::size_t fromCheck = 0, toCheck = 0;  // the two checks of the window, from 0
    bool baseRevisionKept = false;           // both answers were checked against the same song version
    bool issuesCut = false;                  // the rejected answer had more issues than the check keeps
    std::vector<AnswerEntry> unchanged, changed, removed;
};
// Fills issuesCut and the three lists. Every entry of `rejected` that no issue names is in exactly one of them. An added
// note is found again by all its fields, else by track and start (nearest pitch), else by track and pitch (nearest start);
// removed and changed notes by their note id. `song` tells which track names mean the same track.
RepairComparison compareRepair(const Composition& song, const Json& rejected, const std::vector<IngestIssue>& issues, const Json& repaired);

// The notes an answer adds, by origin; numbers from 0, each in exactly one list.
struct NoteOrigins {
    std::vector<std::size_t> generator, toolSelection, answer;
    std::vector<std::string> generatorTools, selectionTools;  // sorted, each once
    bool allToolCallsSeen = true;
};
// The notes seen in the tool calls of one window. The first appearance of a note (start, duration, pitch, velocity) decides.
class WindowToolNotes {
public:
    // One call: its input is read before its result. A result with `notes` and `provenance` is a generator run. A whole answer
    // inside a call (an object with `patch`) is ignored: checking a draft selects nothing.
    void call(const std::string& tool, const Json& input, const ai::ToolOutcome& result);
    int calls() const;
    NoteOrigins originsOf(const std::vector<NoteAdd>& added, bool allToolCallsSeen) const;

private:
    struct Origin {
        bool generator = false;
        std::string tool;
    };
    using NoteKey = std::array<std::int64_t, 4>;
    void read(const Json& value, const Origin& origin, int depth);
    mutable std::mutex m_;
    std::map<NoteKey, Origin> seen_;
    int calls_ = 0;
};
// A window composed by the native engine: every note is generator output.
NoteOrigins nativeOrigins(std::size_t notes);

}  // namespace mg::orch
