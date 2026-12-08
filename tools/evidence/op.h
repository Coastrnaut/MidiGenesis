// `mg_evidence op <verb> ...` (MG-956..959, Round 7 OC): the operator of scripts/experiments/studio.py in C++. It takes
// the same words as `studio.py op`, prints the same mg.r6.operator/0 document (json.dumps(doc, sort_keys=True) + LF),
// exits with the same R6-061 codes and writes the same session files (the hash-chained transcript.jsonl of MG-737,
// the sidecars of MG-740) byte for byte, so a session recorded by either tool verifies and replays through the other.
// Children start from the one closed template table through `mg_evidence_poll exec --spec` (argv list, no shell,
// timeout, the Qt bin folder first on PATH). Declared difference: a child ended by the timeout keeps empty stdout and
// stderr bytes (studio.py kept the partial bytes). Portable standard C++; no Qt, no network.
#pragma once

#include "cli.h"
#include "files.h"
#include "midigenesis/core/json.h"

#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace mgevidence::op {

// studio.py's string unchanged (MG-957 clarification): transcripts written by either tool are byte-identical.
inline constexpr const char* kWrapperVersion =
    "mg.r6.operator/0 (MG-729, transcript/1 MG-737, replay MG-740, dirty MG-888, clock MG-892)";
inline constexpr const char* kOutputSchema = "mg.r6.operator/0";
inline constexpr const char* kTranscriptSchema = "mg.r6.operator.transcript/1";
inline constexpr const char* kPlanSchema = "mg.r6.operator.plan/0";
inline constexpr const char* kReplaySchema = "mg.r6.operator.replay/1";
inline constexpr const char* kLockSchema = "mg.r6.experiment.lock/1";
inline constexpr const char* kGuide = "docs/lab/engineering/rounds/round6/operator/operator-contract.md";
inline constexpr const char* kSchemaFile = "docs/lab/engineering/rounds/round6/operator/schema/transcript.schema.json";
inline constexpr const char* kVolatileFile = "scripts/experiments/studio_volatile.json";
inline constexpr const char* kExperimentsDir = "docs/lab/experiments";
inline constexpr const char* kZero = "0000000000000000000000000000000000000000000000000000000000000000";
inline constexpr double kChildTimeout = 900;

// A refusal with an EXIT key (usage, io, validation, refused) and a stable code (studio.py OpError).
struct OpError : std::runtime_error {
    OpError(std::string k, std::string c, const std::string& message)
        : std::runtime_error(message), key(std::move(k)), code(std::move(c)) {}
    std::string key, code;
};
int exitOf(const std::string& key);  // studio.py EXIT

// ---- options (studio.py parse_options / split_op_options) -------------------------------------------------------
enum class Kind { Value, Flag, List };
using Allowed = std::map<std::string, Kind>;
struct Opts {
    std::map<std::string, std::string> values;
    std::map<std::string, std::vector<std::string>> lists;
    std::set<std::string> flags;
    std::string get(const std::string& name) const;  // "" when absent (Python's falsy opts.get)
    bool has(const std::string& name) const { return values.count(name) > 0; }
    bool flag(const std::string& name) const { return flags.count(name) > 0; }
    std::vector<std::string> list(const std::string& name) const;
};
std::pair<Opts, std::vector<std::string>> parseOptions(const std::vector<std::string>& tokens, const Allowed& allowed);
std::pair<Opts, std::vector<std::string>> splitOpOptions(const std::vector<std::string>& tokens, const Allowed& allowed);
Allowed commonOptions();
Allowed verbOptions(const std::string& verb);
Allowed studioOptions();

// ---- environment ---------------------------------------------------------------------------------------------------
fs::path repo();             // the first folder at or above the tool's folder holding scripts/experiments/studio.py
std::string python();        // MG_EVIDENCE_PYTHON, else python (studio.py sys.executable), recorded as {python}
fs::path home();             // Path.home()
std::string exe(const std::string& name);
std::string canonical(const mg::Json& v);         // json.dumps(sort_keys, separators=(",", ":")) (ASCII)
mg::Json fileSha(const fs::path& p);              // sha256 hex, or null when not a file
bool writeText(const fs::path& p, const std::string& text);  // Path.write_text: "\n" as the platform line end
std::optional<mg::Json> jsonOut(std::string_view data);       // json_out: an object, else nullopt
std::vector<std::string> splitLinesText(const std::string& text);  // str.splitlines (LF, CR, CRLF)
bool isFile(const fs::path& p);

// ---- session (studio.py Session) -----------------------------------------------------------------------------------
using Anchors = std::vector<std::pair<std::string, fs::path>>;
struct Session {
    std::string name;
    fs::path root, sessions, dir, scratch, transcript;
    mg::Json local = mg::Json::object();
    Session(const Opts& opts, bool need = true, bool create = false);
    bool exists() const;
    Anchors anchors(const std::optional<fs::path>& bin = std::nullopt) const;
    std::string anchor(const std::string& value, const std::optional<fs::path>& bin = std::nullopt) const;
    std::string expand(const std::string& value, const std::optional<fs::path>& bin = std::nullopt,
                       const std::optional<fs::path>& scratchOverride = std::nullopt) const;
    std::vector<mg::Json> records() const;
    void append(const std::vector<mg::Json>& recs);
    void create(mg::Json header, const std::vector<mg::Json>& pending, const mg::Json& localDoc);
};

// ---- children (studio.py TEMPLATES, fill, run_child) ---------------------------------------------------------------
using Value = std::variant<std::string, std::vector<std::string>>;
using Values = std::vector<std::pair<std::string, Value>>;  // insertion order, as the Python dict
const std::vector<std::pair<std::string, std::vector<std::string>>>& templates();
const std::vector<std::string>* templateOf(const std::string& id);
std::vector<std::string> fill(const std::string& id, const Values& values);
struct Child {
    mg::Json rec;
    std::string out;
};
Child runChild(Session& s, const std::string& verb, const std::string& tmpl, const std::vector<std::string>& argv,
               const fs::path& bin, const std::optional<fs::path>& scratch = std::nullopt);
std::pair<std::vector<mg::Json>, mg::Json> versionRecords(Session& s, const std::string& verb, const fs::path& bin,
                                                          const std::vector<std::string>& programs);
void keepBlob(const Session& s, const std::string& data);
std::vector<std::pair<std::string, std::string>> scratchHashes(const fs::path& folder);  // Python sorted Path order
std::string programFor(const fs::path& bin, const std::string& wanted = "");

// ---- verbs ---------------------------------------------------------------------------------------------------------
mg::Json verdict(Session& s, const std::string& verb, const std::string& outcome, const mg::Json& step,
                 mg::Json extra = mg::Json::object());
struct Request {
    mg::Json entry;
    std::vector<std::string> extraWords, rest;
};
Request studioRequest(const mg::Json& catalog, std::vector<std::string> rest, const Opts& opts);
mg::Json opPlan(const std::vector<std::string>& tokens);
mg::Json opRun(const std::vector<std::string>& tokens);
mg::Json opStudio(const std::vector<std::string>& tokens);
mg::Json opStatus(const std::vector<std::string>& tokens);
mg::Json opVerify(const std::vector<std::string>& tokens);
mg::Json opReplay(const std::vector<std::string>& tokens);         // op_replay.cpp (MG-958)
mg::Json opReport(const std::vector<std::string>& tokens);         // op_replay.cpp (MG-958)
mg::Json opNewExperiment(const std::vector<std::string>& tokens);  // op_experiment.cpp (MG-959)
mg::Json opFreeze(const std::vector<std::string>& tokens);         // op_experiment.cpp (MG-959)
// The replay comparison form of one output (studio.py Normalizer, MG-958): the volatile json_keys dropped, every anchor
// path (literal, token; both slash forms, case-insensitive) replaced by its token, then canonical JSON; nullopt when the
// bytes are not JSON. Exposed for `mg_evidence op-normalize` (MG-963).
std::optional<std::string> normalizeForReplay(const mg::Json& vol, const std::vector<std::pair<std::string, std::string>>& anchors,
                                              const std::string& data);
std::optional<std::string> revalidate(const Session& s, const mg::Json& entry, const mg::Json& catalog);
const std::vector<std::string>& verbNames();  // studio.py VERBS order

int runOp(const std::vector<std::string>& words, std::string& out, std::string& err);
Command opCommand();
std::vector<Command> opToolCommands();  // op_tools.cpp (MG-963): op-normalize, op-lint

}  // namespace mgevidence::op
