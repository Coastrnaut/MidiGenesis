// MG-978/MG-979 (Round 7 HD): shared code of the fixture-fed entry tests (tests/r6/eNN/test_eNN.cpp).
//
// A converted entry test builds run folders from committed recorded inputs (tests/r6/eNN/recorded.tar.gz:
// cases/<case>.json, blobs/, roots/, extracted at configure time into the build tree with
// tests/r6/eNN/recorded/manifest.json beside them; see recordedRoot()), runs `mg_evidence entry analyze` (and `entry step`, `entry describe`, `run step call-log`) as
// a subprocess and checks the envelope against hand-written constants. No studio process runs. The MG-975 kit plants
// (tests/r6/r7/planted-fixture-kit.json) are applied to a built folder: an unlisted file, a hash mismatch, another run
// id, a missing file, no listing, an extra and a reordered call, a missing required key.
//
// Case file (schema mg.r7.entry_case/1): {entry, case, origin, args, overrides, captured_exit, [base, remove], files}.
// Each file row names its run-folder path and one source: `blob` (blobs/<name> of the entry's recorded archive),
// `src` (a tracked repository file, development input, see srcFile()) or `index` (the recorded/index.jsonl blob whose sha256 fields are
// blank: they are filled from the written bytes, as the runner lists every recorded file). Text blobs carry @RUN@,
// @WORK@ and @SRC@ for the run folder, its parent and the source root. A case with `base` takes the base's rows,
// drops `remove` and replaces or adds its own rows.
//
// Product-free: standard library and mg_test_harness only (T1).
#pragma once

#include "json_canon.h"
#include "report.h"

#include <filesystem>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace r7e {

namespace fs = std::filesystem;

struct Args {
    fs::path evidence;  // mg_evidence executable
    fs::path src;       // source root (development inputs, entry describe root)
    fs::path work;      // scratch folder of this test (removed at exit by Work)
    fs::path python;    // retained Python (residual files), may be empty
    fs::path recorded;  // tests/r6/eNN/recorded (default from --src and the entry folder)
    fs::path devBin;    // --dev-bin: the Release folder (studio binaries and mg_evidence) for the dry runs
    // --plant-override NAME=JSON (repeatable, mutation runs only): merged into every analyze and describe override
    // object, so one registered constant is changed as the old side's mutated analysis copy changes it.
    std::vector<std::pair<std::string, std::string>> plants;
    // --case-alias NAME=OTHER (repeatable, mutation runs only): building case NAME builds the recorded case OTHER, so an
    // input mutation swaps one planted run for another as the old side's mutated simulated studio does.
    std::vector<std::pair<std::string, std::string>> aliases;
    // --mutate NAME (mutation runs only): a named planted change of one test, for an input the recorded cases and the
    // overrides cannot express (the old side makes the same change in its copy).
    std::string mutate;
    std::string error;
};

// --evidence EXE --src DIR --work DIR [--python EXE] [--recorded DIR | --recorded-root DIR]
// recorded defaults to <recorded root>/<entry folder>; the recorded root defaults to recordedRoot().
Args parseArgs(int argc, char** argv, const std::string& entryFolder);

// The build-tree folder holding each entry's extracted recorded inputs (CMAKE_BINARY_DIR/r6-recorded, one eNN folder
// per tests/r6/eNN/recorded.tar.gz plus its recorded/manifest.json; tests/r6/r7/recorded_archives.cmake extracts them
// at configure time after checking the archive's sha256 against tests/r6/recorded-archives.json).
fs::path recordedRoot();

// A case or root row's `src` file: the repository file a.src/<rel>, except a recorded file of an entry
// (tests/r6/eNN/recorded/<file> other than manifest.json), read from that entry's extracted folder beside a.recorded.
fs::path srcFile(const Args& a, const std::string& rel);

// Removes the scratch folder when the test ends (governance.temp_leak).
class Work {
public:
    explicit Work(fs::path p);
    ~Work();
    Work(const Work&) = delete;
    Work& operator=(const Work&) = delete;

private:
    fs::path p_;
};

struct Envelope {
    int exit = -1;
    bool timedOut = false;
    std::string out, err;
    bool parsed = false;
    mgh::JsonValue doc;
    fs::path run;

    const mgh::JsonValue* at(const std::string& pointer) const;  // JSON pointer into the envelope ("/result/outcome")
    bool has(const std::string& pointer) const;
    bool isNull(const std::string& pointer) const;              // present and null
    std::string str(const std::string& pointer) const;          // string value or number spelling, "" otherwise
    double num(const std::string& pointer) const;               // NaN when absent or not a number
    long long integer(const std::string& pointer) const;        // -1 when absent or not an integer
    std::size_t count(const std::string& pointer) const;        // items of an array or members of an object
    std::vector<std::string> keys(const std::string& pointer) const;
    std::vector<std::string> strings(const std::string& pointer) const;
    std::string errorCode() const { return str("/error/code"); }
    std::string errorMessage() const { return str("/error/message"); }
    std::vector<std::string> technicalFailureReasons() const;  // result.technical_failures[].reason
    std::optional<mgh::JsonValue> file(const std::string& rel) const;  // a JSON file the analysis wrote in the run
    std::string brief() const;
};

const mgh::JsonValue* pointer(const mgh::JsonValue& v, const std::string& ptr);
std::string text(const mgh::JsonValue* v);

class Entry {
public:
    Entry(Args args, std::string entry);  // entry "E51"

    const Args& args() const { return a_; }
    const std::string& id() const { return entry_; }

    // Block 1: every file under recorded/ is listed in manifest.json with its sha256 and class, every listed file
    // exists with that hash, every case row's sha256 matches its blob or source file.
    void verifyFixtures(mgh::Report& r, const std::string& idPrefix) const;

    mgh::JsonValue caseDoc(const std::string& name) const;  // resolved (base applied)
    fs::path build(const std::string& caseName, const std::string& folder = std::string()) const;

    // `entry analyze --entry <id> --run <run> <args> [--test-overrides F] --root <src> --json`.
    Envelope analyze(const fs::path& run, const std::vector<std::string>& args,
                     const std::optional<std::string>& overridesJson) const;
    Envelope analyzeCase(const std::string& caseName, const fs::path& run) const;  // the case's args and overrides
    Envelope run(const std::string& caseName, const std::string& folder = std::string()) const;  // build + analyze
    Envelope evidence(std::vector<std::string> args, double timeout = 900.0) const;  // any mg_evidence command (--json)
    Envelope describe(const std::optional<std::string>& overridesJson = std::nullopt) const;

    // Block 4 (O10): the five refusals of recorded inputs on a copy of the built base case, then the planted extra and
    // reordered call through `run step call-log`. Block 5 (condition 10) helper: missingKey replaces one listed call by
    // a valid envelope without `result` keys and expects exit 5 entry.validation.missing_key naming the file.
    // targetCall: the recorded call number to tamper with (0: the last listed call); pick one the analysis reads.
    void o10(mgh::Report& r, const std::string& baseCase, const std::string& idPrefix, int targetCall = 0) const;
    void missingKey(mgh::Report& r, const std::string& baseCase, int call, const std::string& replyJson,
                    const std::string& id) const;

    // Planting helpers on a built run folder.
    static void setCall(const fs::path& run, int call, const std::string& bytes, std::optional<int> exitCode = {});
    static std::string callBytes(const fs::path& run, int call);
    static void relist(const fs::path& run);  // recompute every sha256 in recorded/index.jsonl
    static std::vector<mgh::JsonValue> listing(const fs::path& run);

private:
    std::optional<std::string> withPlants(const std::optional<std::string>& overridesJson) const;
    std::string subst(const std::string& bytes, const fs::path& run) const;
    Args a_;
    std::string entry_;
};

// Planted roots (MG-977/980): an entry whose step list ran inside a planted root (corpus sources, prompt sidecars) has
// recorded/roots/<name>.json (schema mg.r7.entry_root/1, rows `src` or `blob` as the case files; @WORK@ and @SRC@ in a
// blob are the root) and each case names its root (`root`). plantCaseRoot writes one under dir; verifyRoots checks
// every root row's source hash; rootedEntry plants the case's root under the work folder and returns the entry seen
// from it (source root and work folder = the planted root, so run folders sit inside it as recorded).
void plantCaseRoot(const Args& a, const std::string& rootName, const fs::path& dir);
// A `src` row's bytes as the recording read them: the file's bytes when they match sha256, else their CRLF->LF form when
// that matches (eol=crlf checkouts of tests/fixtures/mgl/** against LF-recorded hashes), else the file's bytes.
std::string recordedSource(const fs::path& file, const std::string& sha256);
void verifyRoots(mgh::Report& r, const Args& a, const std::string& idPrefix);
Entry rootedEntry(const Args& a, const std::string& entry, const std::string& caseName);

// The bounded real-binary dry run of a registered entry through the repository's runner (research.r6_eNN_dry_run):
// a planted root under the work folder holding the entry's preregistered text and Index row byte for byte
// (docs/lab/round6/experiments-r6.md), the claim-table rules, tests/fixtures/r6/manifest.json, a copy of
// scripts/experiments/eNN/, the named repository files (`copies`) and planted files (`writes`), frozen with
// `mg_evidence freeze write --root`; the bounds go only through scripts/experiments/eNN/test-overrides.json. Then
// `python -I scripts/experiments/run_experiment.py Exx --root R --dev-bin DIR` (dry: never of record).
struct DryRun {
    int exit = -1;
    bool timedOut = false;
    std::string out, err, freeze;
    std::optional<mgh::JsonValue> result;      // out/r6-dry/E-NN/result.json
    std::vector<mgh::JsonValue> attempts;      // out/r6-dry/E-NN/attempts.jsonl
    fs::path root, outDir;
    std::string brief() const;
    std::vector<std::vector<std::string>> callArgs() const;  // args of every attempts row of kind call
};
// The planted root's scripts/experiments/frozen.json for an entry recorded before a later freeze rule (MG-809: freeze
// never re-judges a recorded entry): the repository's schema, runner version and the entry's recorded row, the claim-
// table rules unhashed; pass it to dryRun as a write so `freeze write` keeps the recorded hash (old EntryRoot recorded).
std::string recordedFrozen(const Args& a, const std::string& entry);
DryRun dryRun(const Args& a, const std::string& entry, const std::vector<std::string>& copies,
              const std::vector<std::pair<std::string, std::string>>& writes,
              const std::optional<std::string>& overridesJson, double timeout = 1500.0,
              const std::vector<std::string>& runnerArgs = {});

// Small JSON edit helpers for planted variants.
mgh::JsonValue parse(const std::string& text);  // throws mgh::JsonError
std::string dump(const mgh::JsonValue& v);       // canonical
bool erase(mgh::JsonValue& doc, const std::string& ptr);              // removes a member or item; false when absent
bool set(mgh::JsonValue& doc, const std::string& ptr, mgh::JsonValue v);  // replaces or adds a member
mgh::JsonValue jstr(const std::string& s);
mgh::JsonValue jnum(const std::string& spelling);
mgh::JsonValue jnull();

// "a=1, b=2" style text of a list for messages.
std::string join(const std::vector<std::string>& v, const std::string& sep = ",");
bool near(double a, double b, double tol = 1e-9);

}  // namespace r7e
