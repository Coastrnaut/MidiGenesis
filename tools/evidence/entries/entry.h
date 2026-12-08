// The entry analyses of mg_evidence (Round 7 M1-M3, shared design D1-D9 in specs/930-mg-930-migrate-e02-to-cli/
// research.md). An entry's Python file under scripts/experiments/eNN/ is a short step list: it makes the studio calls
// (recorded by MG-909), writes steps.json naming which recorded call is which unit, and calls
//   mg_evidence entry analyze --entry Exx --run DIR --mode dry|registered [--test-overrides FILE]
// which reads only listed recorded files and returns the result object the old script returned (and writes the run
// files the old script wrote beside it). `entry describe` prints the registered constants (B1: the C++ table is the one
// source), `entry check-result` refuses a registered result that carries test overrides.
//
// Adding an entry: one eNN.cpp defining EntryDef eNNEntry(), its declaration below and one line in entry.cpp
// allEntries().
#pragma once

#include "cli.h"
#include "files.h"
#include "midigenesis/core/json.h"
#include "recorded.h"

#include <functional>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mgevidence::entries {

inline constexpr const char* kStepsSchema = "mg.entry.steps/1";
inline constexpr const char* kDescribeSchema = "mg.entry.describe/1";
inline constexpr const char* kAnalyzeSchema = "mg.entry.analyze/1";
inline constexpr const char* kStepSchema = "mg.entry.step/1";

struct Constant {
    std::string name;
    mg::Json value;
    bool overridable = false;  // test mode only (`--test-overrides`), never in registered mode
};

// What an analysis reads: the run folder, its steps.json, its recorded inputs and the constants after overrides.
struct EntryInput {
    fs::path runDir;
    mg::Json steps;                         // the parsed steps.json (schema and run id checked)
    const RecordedInputs* recorded = nullptr;
    std::map<std::string, mg::Json> constants;
    mg::Json overrides;                     // the applied overrides object, or null
    // Round 7 M5 (MG-942 R1): `--root DIR`, the repository root an entry reads frozen files from (read-only; empty when
    // not given), `--stage NAME` (default "full") and `--code C` (E50's per-code stages).
    fs::path root;
    std::string stage = "full";
    std::string code;
    const mg::Json& c(const std::string& name) const;  // a constant (throws on an unknown name: a programming error)
};

// What an analysis returns besides its result: the runner applies exclusions (ctx.exclude), technical-failure attempt
// lines and the MG-721 cluster counts; `written` lists the run files the analysis wrote with their sha256.
struct EntryOutput {
    mg::Json result = mg::Json::object();
    mg::Json exclusions = mg::Json::array();         // [{unit, reason}] in call order
    mg::Json technicalFailures = mg::Json::array();  // technicalFailure() records
    mg::Json clusterBootstraps = mg::Json::array();  // cluster count of each two-stage cluster bootstrap
    mg::Json written = mg::Json::object();           // run file -> sha256
    mg::Json statsCalls = mg::Json::array();         // [{function, method}] the stats.CALLS lines of the old script (MG-706 X3)
    mg::Json inputsRead = mg::Json::array();         // MG-943 T003: [{path, sha256}] studio-written run files read (readRunInput)
};

struct EntryDef {
    std::string id;       // "E59"
    std::string summary;  // one line
    std::vector<Constant> constants;
    std::vector<std::string> methods;     // R6-127 method ids the analysis uses
    std::vector<std::string> deviations;  // the method notes the runner writes to deviations.md before the analysis
    std::function<EntryOutput(const EntryInput&)> analyze;
    // `entry step --step NAME` (MG-931 shared step mode): call-plan questions answered from the recorded inputs so far.
    std::map<std::string, std::function<mg::Json(const EntryInput&)>> steps;
    bool needsRoot = false;            // MG-942 R1: exit 2 entry.usage.root_required without --root
    std::vector<std::string> stages;   // MG-942 R1: the stages besides "full" (an unknown stage is exit 2)
};

// MG-942 R8 (condition 5): what an exception escaping a statistic maps to. The analysis ends with exit 1
// `entry.analysis_error` and the message "<Python type>: <text>"; the runner raises that Python type, so the run is
// recorded not_run "analysis_error: <type>" as when the old analysis raised.
struct AnalysisError : std::runtime_error {
    AnalysisError(std::string pyType, const std::string& message) : std::runtime_error(message), type(std::move(pyType)) {}
    std::string type;
};

EntryDef e02Entry();  // MG-930
EntryDef e17Entry();  // MG-932
EntryDef e29Entry();  // MG-933
EntryDef e59Entry();  // MG-934
// Round 7 M2 (MG-935..937, wave 2)
EntryDef e43Entry();  // MG-935
EntryDef e63Entry();  // MG-936
EntryDef e57Entry();  // MG-936
EntryDef e52Entry();  // MG-937
EntryDef e31Entry();  // MG-937
EntryDef e51Entry();  // MG-940 (M4)
EntryDef e48Entry();  // MG-940 (M4)
EntryDef e49Entry();  // MG-940 (M4)
EntryDef e42Entry();  // MG-941 (M4)
EntryDef e47Entry();  // MG-941 (M4)
EntryDef e03Entry();  // MG-938 (M3)
EntryDef e64Entry();  // MG-938 (M3)
EntryDef e01Entry();  // MG-939 (M3)
EntryDef e07Entry();  // MG-939 (M3)
EntryDef e44Entry();  // MG-939 (M3)
// Round 7 M6 (MG-945 E05/E08, MG-946 E09/E11/E10)
EntryDef e05Entry();
EntryDef e08Entry();
EntryDef e09Entry();
EntryDef e11Entry();
EntryDef e10Entry();
// Round 7 M5 (MG-942..944, wave 5)
EntryDef e39Entry();  // MG-942
EntryDef e32Entry();  // MG-942
EntryDef e50Entry();  // MG-943
EntryDef e04Entry();  // MG-943
EntryDef e58Entry();  // MG-944
EntryDef e56Entry();  // MG-944
// Round 7 M7 (MG-947/948, wave 7: infrastructure)
EntryDef e13Entry();  // MG-947 (M7)
EntryDef e60Entry();  // MG-947 (M7)
EntryDef e14Entry();  // MG-947 (M7)
EntryDef e15Entry();  // MG-948 (M7)
EntryDef e26Entry();  // MG-948 (M7)
EntryDef e34Entry();  // MG-949 (M8)
EntryDef e35Entry();  // MG-949 (M8)
EntryDef e36Entry();  // MG-949 (M8)
EntryDef e41Entry();  // MG-949 (M8)
EntryDef e65Entry();  // MG-949 (M8)
EntryDef e46Entry();  // MG-949 (M8)
EntryDef e06Entry();  // MG-931 (M9)

const std::vector<EntryDef>& allEntries();
const EntryDef& findEntry(const std::string& id);  // EvidenceError exit 2 for an unknown entry

// Condition 9 (lead rule 2026-12-07): studio output is never read with a silent default. need() returns the value of a
// required key, or throws exit 5 `entry.validation.missing_key` naming the key path and the recorded file; a value the
// product emitted (null, "", []) is returned as is. needObject/needArray/needString also check the type
// (`entry.validation.key_type`).
const mg::Json& need(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file);
const mg::Json& needObject(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file);
const mg::Json& needArray(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file);
const mg::Json& needString(const mg::Json& obj, const std::string& key, const std::string& where, const std::string& file);

// The C13 raw table (mg.multiverse.raw/1) as stats.raw_row, raw_arm_rows and write_raw_table wrote it (E02, E29).
// SeedValues: the seeds where one arm ran, in run order, with the value (nullopt = ran, value unknown).
using SeedValues = std::vector<std::pair<std::int64_t, std::optional<double>>>;
mg::Json rawRow(const std::string& unit, const std::string& reference, std::optional<double> value, const mg::Json& seed,
                bool ok);
std::vector<mg::Json> rawArmRows(const std::string& unit, const std::string& reference,
                                 const std::vector<std::int64_t>& seeds, const SeedValues& a, const SeedValues& b);
void writeRawTable(const EntryInput& in, EntryOutput& out, const std::vector<mg::Json>& rows, const std::string& reference);

// MG-943 T003: a studio-written file read from inside the run folder (`rel` relative to it, '/' separators): its bytes,
// or nullopt when it is absent; every file read is listed in `out.inputsRead` ({path, sha256}, in read order) and the
// envelope's `inputs_read`. A path that leaves the run folder (absolute, `..`) is refused with exit 7
// `entry.refused.outside_run` before anything is read.
std::optional<std::string> readRunInput(const EntryInput& in, EntryOutput& out, const std::string& rel);

// MG-943 T015 / MG-944 T015 (R8 test-mode throw hook): the reserved test override `__raise` (a Python exception type
// name such as "ZeroDivisionError") makes `entry analyze` end as a raising statistic does: exit 1
// `entry.analysis_error` "<type>: planted raise (test overrides)". Test overrides are refused in registered mode, so
// the hook never reaches a run of record; `entry describe` does not list it as a constant.
inline constexpr const char* kPlantedRaise = "__raise";

// Writes a run file with Python's json.dumps(indent=1, sort_keys=True) and write_text, and lists it in `out.written`.
void writeRunJson(const EntryInput& in, EntryOutput& out, const std::string& name, const mg::Json& doc);

std::vector<Command> entryCommands();
bool m3HasSteps(const std::string& id);  // m3step.cpp (MG-938, MG-939): E64 and E44 have M3 steps
Outcome runM3Step(const Args& a);        // `entry step` for those entries (--run-id, --call)

}  // namespace mgevidence::entries
