// MG-980..MG-982 (Round 7 HE): shared test code of the converted in-process entry tests (research.r6_eNN).
//
// The old tests loaded an entry's analysis.py in process with a fake studio class. The converted tests feed the
// migrated `mg_evidence entry describe|step|analyze --entry Exx` (input-file contract, row O10) recorded run folders
// laid out as the runner writes them (MG-909: steps.json, recorded/index.jsonl, recorded/call-NNNN.json): a planted
// studio written in the test (the old fake studio's answers, kind P) or real-shaped replies (pinned captures) is
// recorded call by call in the order of the entry's thin step list, then the analysis reads the folder. mg_evidence
// runs only as a subprocess (T4); nothing here includes or links product code (T1). Product-free: standard library,
// tests/harness and tests/r6/hb.
#pragma once

#include "hb_evidence.h"
#include "report.h"

#include <filesystem>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace he {

namespace fs = std::filesystem;
using mgh::JsonValue;

// Options of a converted entry test: --evidence <mg_evidence> --python <python> --src <repository root>
// [--dev-bin <folder of midigenesis_ws and the studio CLIs>] [--work <scratch folder>] [--mutate <check id>[,<id>...]].
struct Args {
    fs::path evidence, python, src, devBin, work;
    std::set<std::string> mutate;  // check ids whose condition is inverted (mutation run, never in CTest)
    std::string error;
    bool hasDevBin() const { return !devBin.empty(); }
};
Args parseArgs(int argc, char** argv);

// The OK-line report with mutation support: a check whose id is in Args::mutate has its condition inverted, so the
// mutation run can show that the converted assertion is live (old: the expected literal changed in a copy of the old
// test; new: --mutate <id>; both must fail).
class Checks {
public:
    Checks(std::string name, std::set<std::string> mutate);
    bool expect(bool cond, const std::string& id, const std::string& message = std::string());
    // Passes a child's output through and records one check (the residual step).
    int done();
    int count() const { return report_.checks(); }

private:
    mgh::Report report_;
    std::set<std::string> mutate_;
};

// ------------------------------------------------------------------------------------------------- JSON helpers
JsonValue J(const std::string& text);                        // a literal (throws on a typo in the test)
std::optional<JsonValue> parse(const std::string& text);     // nullopt when not JSON
// Member or item by a dotted path ("result.primary.n", "items.0.id"); nullptr when absent.
const JsonValue* at(const JsonValue& v, const std::string& path);
std::string str(const JsonValue* v);                         // string value, number spelling, or "" for other kinds
double num(const JsonValue* v, double fallback = -1e300);    // a number (fallback when absent or not a number)
long long integer(const JsonValue* v, long long fallback = -1);
bool isNull(const JsonValue* v);                             // absent or null
bool isTrue(const JsonValue* v);
std::size_t size(const JsonValue* v);                        // items of an array, members of an object, 0 otherwise
std::vector<std::string> strings(const JsonValue* v);        // the string items of an array
std::string dump(const JsonValue& v);                        // canonical (sorted keys, no whitespace)
std::string quote(const std::string& s);                     // a JSON string literal
std::string list(const std::vector<std::string>& items);     // ["a", "b"] as JSON text
bool contains(const std::string& hay, const std::string& needle);
std::string lower(std::string s);
std::string fmt2(long long n);                               // two digits, zero padded

// ------------------------------------------------------------------------------------------------- run folders
// The studio exit of one recorded call: an integer or the runner's "timeout".
struct Exit {
    long long code = 0;
    bool timeout = false;
    static Exit of(long long c) { return Exit{c, false}; }
    static Exit timedOut() { return Exit{0, true}; }
};

// One run folder of an entry as the runner writes it, and the mg_evidence subprocess calls on it.
class Run {
public:
    Run(const Args& args, const fs::path& dir, std::string entry, std::string runId = "r7-he");
    const fs::path& out() const { return out_; }
    const std::string& runId() const { return runId_; }
    long long calls() const { return calls_; }
    // Records one studio call (stdout bytes, exit) as recorded/call-NNNN.json with its listing line; returns the call
    // number. program/config as the step list passes them to ctx.studio.
    long long studio(const std::vector<std::string>& argv, Exit exit, const std::string& stdoutBytes,
                     const std::string& program = "midigenesis_ws", const std::string& config = "release");
    void writeIndex() const;  // recorded/index.jsonl from the lines recorded so far
    const std::vector<std::string>& indexLines() const { return lines_; }
    void writeSteps(const std::string& jsonText) const;  // steps.json, as given
    // --test-overrides file for every `entry` command (empty text: none); --root for analyze/step (empty: none).
    void setOverrides(const std::string& jsonText);
    void setRoot(const fs::path& root) { root_ = root; }
    // Relative path from the run folder to p with '/' separators (steps.json "root").
    std::string relFromOut(const fs::path& p) const;
    // `mg_evidence <args> --json` in the run folder's parent.
    hb::EvidenceRun evidence(std::vector<std::string> args, double timeoutSeconds = 900.0) const;
    hb::EvidenceRun describe() const;
    hb::EvidenceRun step(const std::string& name, const std::string& mode = "dry",
                         const std::vector<std::string>& extra = {}) const;
    // writeIndex(), then `entry analyze --entry E --run out --mode M [--test-overrides F] [--root R]`.
    hb::EvidenceRun analyze(const std::string& mode = "dry", const std::vector<std::string>& extra = {}) const;

private:
    const Args& args_;
    fs::path dir_, out_, overrides_, root_;
    std::string entry_, runId_;
    long long calls_ = 0;
    std::vector<std::string> lines_;
};

// The registered constants of an entry (`entry describe`): name -> value, and the overridable names.
struct Describe {
    bool ok = false;
    std::map<std::string, JsonValue> constants;
    std::set<std::string> overridable;
    JsonValue doc;
};
Describe describe(const Args& args, const std::string& entry);

// The result object of an analyze envelope ("result.result"), or nullptr.
const JsonValue* result(const hb::EvidenceRun& r);
// The error code of a refused envelope ("error.code").
std::string errorCode(const hb::EvidenceRun& r);
std::string errorMessage(const hb::EvidenceRun& r);

// ------------------------------------------------------------------------------------- O10 and condition 10
// Planted copies of a finished run folder (src) for the row O10 refusals: each returns the copy's folder.
enum class Plant { Unlisted, HashMismatch, OtherRun, Missing, NoListing };
fs::path plantCopy(const fs::path& src, const fs::path& dest, Plant kind, long long call);
// Replaces the bytes of one recorded call in a copy and fixes its listing sha256 (a planted reply, still listed).
fs::path replaceCall(const fs::path& src, const fs::path& dest, long long call, const std::string& bytes);

// The O10 group of one entry on a finished run folder: unlisted, hash mismatch, missing (each a technical failure or
// an exit-7 refusal as the entry reads it), no listing (exit 7 entry.refused.recorded.no_manifest), another run id
// (exit 7 entry.refused.recorded.other_run), and the call-log difference of a planted extra and reordered call
// through `mg_evidence run-step` semantics (the runner's call_log_difference). `call` is a call the analysis reads.
// prefix is the check id prefix ("E05-O10").
void o10Group(Checks& c, const Args& args, const Run& base, const std::string& entry, const std::string& mode,
              long long call, const std::string& prefix, const std::vector<std::string>& extraAnalyze = {});

// --------------------------------------------------------------------------------------- dry run (runner, T4)
// A planted root holding ONE real preregistered entry (its section of docs/lab/round6/experiments-r6.md and its Index
// row, byte for byte), the claim-table rules, the fixture manifest and the entry's scripts/experiments/eNN/*.py, frozen
// with the retained `python -I scripts/experiments/freeze.py --write --root ROOT`; the repository's runner runs the
// entry on it in dry mode (`python -I scripts/experiments/run_experiment.py Exx --root ROOT [--dev-bin DIR]`). Never
// of record; nothing is written to the repository.
class EntryRoot {
public:
    EntryRoot(const Args& args, const fs::path& tmp, const std::string& entry,
              const std::map<std::string, std::string>& files = {});
    bool frozen() const { return frozen_; }
    const std::string& freezeMessage() const { return freezeMsg_; }
    const fs::path& root() const { return root_; }
    fs::path out() const;
    // Dry run through the runner; result = parsed result.json when written.
    mgh::RunResult run(std::optional<JsonValue>& result, const std::vector<std::string>& extra = {},
                       double timeoutSeconds = 900.0) const;

private:
    const Args& args_;
    fs::path tmp_, root_;
    std::string entry_;
    bool frozen_ = false;
    std::string freezeMsg_;
};

// A scratch folder for one test run (removed at exit unless MG_HE_KEEP is set).
class Scratch {
public:
    Scratch(const Args& args, const std::string& name);
    ~Scratch();
    Scratch(const Scratch&) = delete;
    Scratch& operator=(const Scratch&) = delete;
    const fs::path& path() const { return path_; }

private:
    fs::path path_;
};

// The old analysis source (pre-migration oracle export or the step list) has no network or process module import: the
// import lines of a Python file read as text (`import x`, `from x import y`, first dotted part). Used for the old
// "no network or process module imported" assertions without importing the file.
std::set<std::string> pythonImports(const std::string& source);

// Runs the entry's residual Python file (python -I tests/r6/eNN/residual_eNN.py) and records one check; its output is
// passed through.
void residualStep(Checks& c, const Args& args, const std::string& entryFolder, const std::string& id,
                  const std::vector<std::pair<std::string, std::string>>& env = {});

}  // namespace he

namespace he {
// T017: tests/r6/<entryFolder>/fixtures/MANIFEST.json (schema mg.r7.entry_fixtures/1) lists every fixture file the
// test reads with its sha256, input class (D, S, P or I; never registered) and origin. One check: every listed file
// exists with its sha256, every file under the entry's fixtures/ folder is listed, no class is outside D/S/P/I and no
// path is listed twice.
void manifestCheck(Checks& c, const Args& args, const std::string& entryFolder, const std::string& id);
}  // namespace he
