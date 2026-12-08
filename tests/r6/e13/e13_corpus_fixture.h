// MG-974 (Round 7 HC): test-only C++ port of e13_fixture.py and of the EntryRoot planter of tests/r6/runner/entry_plant.py
// for research.r6_e13 and research.r6_e13_loader_parity. The synthetic recorded corpus is shaped like the MG-286
// cell/wire, MG-375 wire-tree and MG-642 stage schemas the corpus loader reads; every count the tests expect is planted
// here and listed in kExpected. The planted root holds the real E13 entry and its Index row byte for byte, frozen with
// the retained `python -I scripts/experiments/freeze.py --write --root ROOT` (T4), and is run by the repository's runner
// `python -I scripts/experiments/run_experiment.py E13 --root ROOT [--dev-bin DIR]` in dry mode, never of record.
// e13_fixture.py and entry_plant.py stay: MG-947's test_e13_entry.py imports them.
#pragma once

#include "r6_test_util.h"

#include <filesystem>
#include <map>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace e13 {

namespace fs = std::filesystem;
using mgh::JsonValue;

extern const char* const kRun;    // ev/MG-286/real-claude-fixture
extern const char* const kTree;   // ev/MG-375/real-local-fixture
extern const char* const kSong;   // ev/MG-642/real-song-fixture
extern const char* const kAudit;  // tests/fixtures/r6/e13/mock-session-audit.json
extern const char* const kSourcesFile;

// (provider, class) -> calls, with_result, cap_stops, refusals, malformed, usage_incomplete
using Row = std::tuple<long long, long long, long long, long long, long long, long long>;
const std::map<std::pair<std::string, std::string>, Row>& expected();
constexpr long long kCallCap = 3;
constexpr long long kCallWithResult = 7;  // pooled over call records: claude 2 of 4, local 1 of 3
// source id -> kind -> count
const std::map<std::string, std::map<std::string, long long>>& sources();

// e13_fixture.corpus_files(with_results): repository-relative path -> bytes.
std::map<std::string, std::string> corpusFiles(bool withResults = true);

struct Tools {
    std::string python;
    fs::path repo;
    fs::path devBin;  // folder of midigenesis_studio_core and mg_evidence; empty = no binaries
};

// One planted root (EntryRoot): tmp/root with the real E13 entry, the runner inputs and `files`.
class Root {
public:
    // files: path -> bytes; a path mapped to the marker kCopy is copied from the repository.
    Root(const Tools& tools, const fs::path& tmp, const std::map<std::string, std::string>& files);
    static const std::string kCopy;
    const fs::path& root() const { return root_; }
    const fs::path& tmp() const { return tmp_; }
    fs::path out() const { return root_ / "out" / "r6-dry" / "E-13"; }
    // Dry run of E13 through the repository's runner; result is the parsed result.json when written.
    r6t::Proc run(bool withBinaries, std::optional<JsonValue>& result) const;
    std::vector<JsonValue> attempts() const;  // attempts.jsonl lines
    bool frozen() const { return frozen_; }
    std::string freezeMessage() const { return freezeMsg_; }

private:
    Tools tools_;
    fs::path tmp_, root_;
    bool frozen_ = false;
    std::string freezeMsg_;
};

// plant(with_corpus, with_results, paper_figures): the files map of e13_fixture.plant (without the oracle analysis: the
// converted tests run the repository's migrated E13). figuresPy is the paper_figures.py text, or "" for none.
std::map<std::string, std::string> plantFiles(bool withCorpus, bool withResults, const std::string& figuresPy);

}  // namespace e13
