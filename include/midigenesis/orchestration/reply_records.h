#pragma once
// MG-4907: MG-2871's diagnosis (truncation_diagnosis.h) on the stored records of a run, Qt-free. It reads files and adds keys to a
// record line; it sends nothing, writes no file and books nothing. What a record doesn't hold stays "unknown", never 0.
// Contract: specs/4907-mg-4907-mg2871-diagnosis-reachable/contracts/replies.md.
#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/truncation_diagnosis.h"

namespace mg::orch {

inline constexpr const char* kReplyDiagnosisSchema = "mg.reply_diagnosis/1";

// Adds visible_chars, tools_offered, reasoning_reported, notes_parsed, candidates and diagnosis to a `result` line of wire.jsonl whose
// other keys (role, ok, stop_reason, usage, tool_calls, failure) are set. A request that never left the program gets none.
// `text`: the visible answer, also one that the program refused. `calls`: null when the line's tool calls are only a number.
void addReplyFacts(Json& line, const std::string& text, const std::vector<ai::ToolCall>* calls, bool reasoningReported, int toolsOffered);
void addReplyFacts(Json& line, const ai::StructuredResponse& r, int toolsOffered);

// The diagnosis of one `result` line, older lines included. A request of which nobody knows whether it arrived has status unknown and cause
// uncertain; it is no reply, so it is no row of RunReplies (ruling 589). `musicRefused`: the run's result says that the program refused this answer.
Json diagnoseLine(const Json& line, bool musicRefused = false);

struct ReplyRow {
    int song = 0, attempt = 0;  // a factory run; 0 = a research run
    std::string id, lineage;
    ReplyFacts facts;
    bool known = true;  // false: the record doesn't say whether an answer came
    Json diagnosis;
};
// A request that was sent, or may have been, and whose end nobody knows. It may have been charged.
struct OpenRequest {
    int song = 0, attempt = 0;  // a factory run; song 0 there = the log doesn't say which
    std::string id, role, code;  // a research run: the request's id and role; code: what ended it for the program, "" = no end is recorded
};
struct RunReplies {
    std::string run;  // the folder's name
    bool factory = false, mock = false, planFailed = false;
    int neverSent = 0, unreadableLines = 0;
    std::vector<OpenRequest> withoutEnd;  // also a request whose arrival is uncertain
    std::vector<ReplyRow> rows;
    std::vector<std::pair<int, std::string>> songs;  // a factory run: number and title of every song
};
// `log`: the text of wire.jsonl; `result`: result.json, or null. One line per answer, each id once.
RunReplies repliesOfLog(const std::string& log, const Json& result, const std::string& run);
// A song factory run (run.json) or a research run (wire.jsonl). Errors: replies.folder, or that of the file that can't be read.
Result<RunReplies> readRunReplies(const std::filesystem::path& runDir);

Json repliesJson(const std::vector<RunReplies>& runs);
std::string repliesText(const std::vector<RunReplies>& runs);

}  // namespace mg::orch
