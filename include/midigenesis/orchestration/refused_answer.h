#pragma once
// MG-4131: an AI answer that was refused after it was received. The reason is said in words (track, bar, beat, what is
// wrong), and the answer's notes are kept in the song, so that work that was paid for is not lost. A refused answer is no
// candidate: it can be read (AI activity, "Refused AI answers"), not approved. The record holds notes, codes and the
// program's own sentences, never the words of the answer. Part of mg_core: no Qt, no network.
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/orchestration/result_ingestion.h"
#include "midigenesis/workspace/ids.h"
#include "midigenesis/workspace/service.h"
#include "midigenesis/workspace/store.h"

namespace mg::orch {

inline constexpr const char* kRefusedAnswerEvent = "answer.refused";
inline constexpr const char* kRefusedAnswerSchema = "mg.answer.refused/1";
inline constexpr std::size_t kMaxRefusalReasons = 20;   // kept
inline constexpr std::size_t kShownRefusalReasons = 3;  // in a status text
inline constexpr std::size_t kMaxRefusedNoteLines = 64;

// One sentence for each issue, at most kMaxRefusalReasons: "Guitar, bar 5, beat 3: pitch 35 (B1) is outside ...". `patch` is
// the change that was checked (nullptr: it could not be read). No issue at all means that the answer changes no note.
std::vector<std::string> refusalReasons(const Composition& song, const NotePatch* patch, const std::vector<IngestIssue>& issues);
// The first kShownRefusalReasons sentences, then "and N more".
std::string refusalText(const std::vector<std::string>& reasons);

struct RefusedAnswer {
    std::string id;     // event id (reading only)
    std::string of;     // id of the contextual action or the revision request
    ws::TaskId task;
    std::string title;  // "Vary selection: Guitar, bars 5-6"
    std::string code;   // ingest.* or the code of the failure
    std::vector<std::string> reasons;
    std::size_t more = 0;  // reasons that were not kept, repeated ones included
    std::optional<NotePatch> notes;  // nullopt: no notes could be read
    std::vector<std::string> lines;  // the notes in words, at most kMaxRefusedNoteLines
    std::string model;               // the model that served it, "" = unknown
    bool mock = false;
    ws::UtcTime at;
    std::string text() const;  // one line for the list
};
// `answer` is the mg.role.result as received. Fills code, reasons, notes and lines; a track that the song does not have
// loses its name.
RefusedAnswer describeRefusedAnswer(const Composition& song, const Json& answer, const std::vector<IngestIssue>& issues);
// Writes the record and its notes in one transaction. Errors: ws.store.*, ws.id.*.
Status keepRefusedAnswer(ws::WorkspaceService& song, ws::IdGenerator& ids, const RefusedAnswer& answer, ws::UtcTime at);
struct RefusedAnswerList {
    std::vector<RefusedAnswer> answers;  // newest first
    std::size_t unreadable = 0;          // damaged records or notes; the others are still listed
};
// Reads only. Errors: ws.store.*.
Result<RefusedAnswerList> refusedAnswers(ws::WorkspaceStore& store);

// Where the person finds them: "The answer is kept: AI activity, Refused AI answers. Nothing was sent again." `withNotes` of
// the `answers` have readable notes. "" for no answer.
std::string refusedAnswerPlace(int answers, int withNotes);

}  // namespace mg::orch
