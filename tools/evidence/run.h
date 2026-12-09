// `mg_evidence run` (MG-951/952, Round 7 OA): the run_experiment.py runner path in C++. The run driver (run.cpp)
// ports main, Run.__init__, the seven checks (through the MG-915 preflight), the start of the analysis step, the
// cluster-count gate, validate and the manifest; the finish (run_render.cpp, MG-952) renders result.md, the wording
// guard, deviations.md, manifest.json, the --evidence-dir copy and the outcome line. The analysis itself stays the
// entry's Python module, run by `python -I scripts/experiments/run_experiment.py analysis-step --state FILE`, whose
// forwarding context calls `mg_evidence run step <kind>` once per Context method call (run_steps.cpp). The shared run
// state lives in RUN_OUT/.mg-run/ (run_state.cpp) and is removed before the run ends.
// Children (studio, MCP host, legacy CLI, mg_evidence entry) start through `mg_evidence_poll exec|run --spec FILE`,
// because the process helper has no timeout, environment or quoting for JSON arguments (MG-951 lead decision,
// reversible); the analysis step and git start through the process helper. Portable standard C++; no Qt, no network.
#pragma once

#include "cli.h"
#include "files.h"
#include "midigenesis/core/json.h"

#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace mgevidence::run {

inline constexpr const char* kStateDir = ".mg-run";
inline constexpr const char* kRecordedIndex = "recorded/index.jsonl";
inline constexpr const char* kRunSchema = "mg.evidence.run/1";
inline constexpr const char* kStepSchema = "mg.evidence.run_step/1";
inline const char* const kRunFiles[] = {"manifest.json", "attempts.jsonl", "deviations.md", "result.json", "result.md"};

// RUN_OUT/.mg-run/state.json: the run's fixed fields and the counters the steps advance (data-model.md).
struct State {
    fs::path root, out, songsDir;
    std::string entry, number, mode, runId;
    bool mock = false;
    mg::Json seeds = mg::Json::array();
    std::vector<std::pair<std::string, fs::path>> binDirs;  // configuration order (release, core-release, fp-fast-probe)
    mg::Json fixtureManifest;
    bool fallbackActive = false;
    mg::Json methodsRefused = mg::Json::array();
    fs::path tool, poller;  // mg_evidence and mg_evidence_poll
    // advanced by the steps
    long long seq = 0, calls = 0, exclusions = 0, songCount = 0;
    mg::Json kept = mg::Json::array();               // resolved paths of the kept songs (Context.songs_kept)
    mg::Json notes = mg::Json::array();              // Context.notes
    mg::Json clusterBootstraps = mg::Json::array();  // Context.cluster_bootstraps (ctx.evidence)
    mg::Json inputsRead = mg::Json::array();         // Context.inputs_read (ctx.evidence entry analyze, MG-943 T003)
    mg::Json deviations = mg::Json::array();         // Run.deviations (runner first, then the declared ones)
    mg::Json technicalFailure;                       // condition 10: the first missing required key, or null
};

fs::path stateFile(const fs::path& out);
std::optional<State> loadState(const fs::path& out);
bool saveState(const State& s);
mg::Json stateJson(const State& s);

// Context._append: json.dumps(dict(rec, seq=n), sort_keys=True) + "\n" appended to attempts.jsonl.
void appendAttempt(State& s, mg::Json rec);
// Context.rel / Context.short (a path under the home folder as ~/<rest>, chore C46a-2)
fs::path homePath();                               // Path.home() (USERPROFILE on Windows, HOME elsewhere)
std::string relOf(const fs::path& root, const std::string& value);
std::string shortOf(const fs::path& root, const std::string& value);
// An absolute path inside the root, relative to it; any other absolute path as `placeholder` (no local layout)
std::string rootRelOr(const fs::path& root, const std::string& value, const std::string& placeholder);
std::string nativeString(const fs::path& p);       // str(Path) as Python prints it on this platform
fs::path resolvePath(const fs::path& p);           // Path.resolve() (absolute, symlinks followed where they exist)
bool samePath(const fs::path& a, const fs::path& b);  // Path == Path (case-insensitive on Windows)
std::string sha256Path(const fs::path& p);         // run_experiment.sha256_path (a folder: its file lines)
bool copyAny(const fs::path& src, const fs::path& dest);
std::string utcNow();                              // %Y-%m-%dT%H:%M:%SZ
fs::path binDir(const State& s, const std::string& cfg, bool* found);
std::optional<std::string> qtBinOf(const fs::path& folder);  // run_experiment.qt_path_env's Qt bin folder
std::string onPath(const std::string& program);    // a bare program name looked up on PATH (run_prereg.cpp)
bool writeDeviationsPrewrite(const State& s);      // deviations.md before the analysis (run_experiment.py:1447-1450)

// One child start through mg_evidence_poll (`exec`, or `run` with polling).
struct Launch {
    std::vector<std::string> argv;
    std::optional<std::string> pathAppend;  // the Qt bin folder (qt_path_env)
    mg::Json envSet;                         // object of extra variables, or null
    std::optional<std::string> cwd, stdinData;
    double timeout = 300;
    bool poll = false;
};
struct Launched {
    bool started = false;
    std::optional<long long> exit;  // nullopt: the timeout ended it
    std::string out;                // stdout bytes (empty on a timeout)
    mg::Json report;                // the poll report (poll only)
    std::string error;              // why it did not start
};
Launched launch(const State& s, const Launch& l);

// `mg_evidence run step <kind> --run RUN_OUT --call FILE` (run_steps.cpp): the answer document and the exit (0, 5).
struct StepAnswer {
    int exit = 0;
    mg::Json answer;
};
StepAnswer runStep(const std::string& kind, const fs::path& out, const mg::Json& call);

// An ordered JSON value (document order kept): Python's dicts keep insertion order, which repr() and str() inside
// result.md follow (MG-952 research R2). Rendering only; result.json is written from mg::Json (sorted keys).
// A member is a plain struct (first, second) rather than std::pair: a std::pair of the still-incomplete OValue inside
// the variant does not compile with Clang and libstdc++ (std::pair requires complete types); std::vector of an
// incomplete struct is allowed.
struct OValue;
struct OMember;
using OArray = std::vector<OValue>;
using OObject = std::vector<OMember>;
struct OValue {
    std::variant<std::monostate, bool, long long, double, std::string, OArray, OObject> v;
    bool isNull() const { return v.index() == 0; }
    bool isObject() const { return v.index() == 6; }
    bool isArray() const { return v.index() == 5; }
    const OValue* get(const std::string& key) const;  // nullptr when absent or not an object
    void set(const std::string& key, OValue value);   // dict[key] = value (existing keys keep their position)
};
struct OMember {
    std::string first;
    OValue second;
};
std::optional<OValue> parseOrdered(const std::string& text);  // json.loads (NaN, Infinity accepted)
mg::Json toJson(const OValue& v);
OValue fromJson(const mg::Json& v);
std::string pyReprO(const OValue& v);
std::string pyStrO(const OValue& v);
std::string fmtO(const OValue& v);  // run_experiment.fmt
bool truthy(const OValue& v);       // bool(v)

// The finish (run_render.cpp, MG-952): everything run_experiment.py's Run.finish does after the result exists.
struct FinishInput {
    fs::path root, out;
    std::optional<fs::path> evidenceDir;
    OValue result;                 // the result as the analysis built it (or the refusal), before finish adds fields
    int exitCode = 0;
    mg::Json manifest;             // Run.manifest(outcome, exit) without the outcome/exit fields filled
    std::vector<std::string> deviations;
    mg::Json notes = mg::Json::array();
    mg::Json addFields;            // the entry fields finish adds (object, in finish's order of keys)
    std::vector<std::string> addOrder;
    std::optional<std::string> fallbackUsed;
    mg::Json rawTables;            // {"raw.json": sha} | {"not_representable": text} | null
    mg::Json inputsRead = mg::Json::array();  // the run files the C++ analyses read; listed in manifest.json when non-empty
    std::string entryId, printableArgv, drivingCommit;
};
// Writes the run files and returns the exit code (3 on an unwritable folder, 5 on a non-finite number); `outText`
// receives the outcome line, `errText` the diagnostics.
int finish(FinishInput in, std::string& outText, std::string& errText);
std::string renderMd(const OValue& result);  // run_experiment.render_md

std::vector<Command> runCommands();  // run_commands.cpp: `run`, `run step`
// run.cpp
Outcome runEntryCommand(const Args& a);
Outcome freezeEnvCommand(const Args& a);  // run.cpp: `freeze-env` (MG-769 amendment 001)
// run_prereg.cpp: run --entry docs/lab/experiments/<name>/prereg.md
Outcome runPreregCommand(const Args& a, const std::string& entry);

}  // namespace mgevidence::run
