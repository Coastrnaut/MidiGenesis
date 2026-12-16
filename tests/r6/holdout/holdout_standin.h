// MG-974 (Round 7 HC): test-only C++ port of tests/r6/holdout/standin.py (MG-776 synthetic stand-in holdout) for the
// converted holdout tests. Never touches the real sealed set: everything lives in a scratch folder given on the
// command line (under the build tree). Builds
//   sealed/  30 briefs, 30 target sidecars and 12 MGL songs, all synthetic, in the plan item 245 layout (same bytes as
//            standin.py standin_files)
//   repo/    a planted git root with tests/fixtures/r6/holdout/sealed.sha256 listing the sealed folder in the R6-245
//            format and, on request, an evidence-build record naming a source commit
// Subjects, as subprocesses (T4): the unseal is the retained `python -I scripts/experiments/corpus.py holdout unseal`;
// verification is `midigenesis_studio_core studio corpus holdout-verify --root` (MG-913, the owner after G6).
// standin.py itself stays for tests/r6/e43 and tests/r6/e63.
#pragma once

#include "r6_test_util.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace hs {

namespace fs = std::filesystem;

extern const char* const kHashFile;      // tests/fixtures/r6/holdout/sealed.sha256
extern const char* const kHoldout;       // tests/fixtures/r6/holdout
extern const char* const kUnseal;        // tests/fixtures/r6/holdout/unseal.json
extern const char* const kEvidenceBuild; // docs/lab/engineering/rounds/round6/evidence-build.json

struct Tools {
    std::string python;       // python executable (the unseal stays Python, T4)
    std::string midigenesis;  // midigenesis CLI (the unseal validates the songs with it)
    std::string studio;       // midigenesis_studio_core (holdout-verify)
    std::string git;          // git executable
    fs::path repo;            // repository root (scripts/experiments/corpus.py)
    fs::path scratch;         // the scratch folder (under the build tree)
};

// Parses --python --midigenesis --studio-core --git --repo --scratch; returns false (and prints usage) on a missing one.
bool parseTools(int argc, char** argv, Tools& t);

using Files = std::map<std::string, std::string>;  // relative path -> bytes (sorted like Python's sorted(dict.items()))

Files standinFiles(int invalidSong = 0);
std::string renderHashFile(const Files& files);
std::string setHash(const Files& files);  // the last word of the rendered hash file

// One subprocess answer; doc is the corpus.py JSON (unseal) or the studio result (verify), when the output parses.
struct Answer {
    int code = -1;
    std::string out;
    std::string err;
    std::optional<mgh::JsonValue> doc;
    std::string outcome() const;      // doc.outcome or ""
    std::string problemsJson() const; // json.dumps(doc.problems) as Python prints it
};

std::string git(const Tools& t, const fs::path& root, const std::vector<std::string>& args);  // throws on failure

class StandIn {
public:
    StandIn(const Tools& tools, int invalidSong = 0, bool evidenceBuild = true);
    ~StandIn();
    StandIn(const StandIn&) = delete;
    StandIn& operator=(const StandIn&) = delete;

    fs::path write(const std::string& rel, const std::string& bytes);
    std::string commit(const std::string& message);
    std::string freeze(const std::string& sourceCommit = std::string());
    Answer runCorpus(const std::vector<std::string>& args);  // python -I corpus.py holdout <args> --root <repo>
    Answer unseal(const std::optional<fs::path>& source = std::nullopt);
    Answer verify();
    std::vector<std::string> holdoutFiles() const;

    const Tools& tools;
    fs::path tmp;
    fs::path sealed;
    fs::path repo;
    Files files;
    std::string sourceCommit;
};

// Repository mode: holdout-verify on the real repository root (reads only the committed seal record folder).
Answer verifyRoot(const Tools& t, const fs::path& root);

}  // namespace hs
