#pragma once
// MG-913 (Round 7 G6): the recorded-plan corpus loader, source census, frozen prompt attribute sidecars (rule
// r6-attr-1), MGL diagnostic taxonomy and holdout seal verification of scripts/experiments/corpus.py, in Qt-free
// mg_core. The single reader of the recorded LLM data: it reads only the sources the source list names and copies no
// reply, prompt, plan or message text. Studio commands `corpus census|read|attributes|taxonomy|holdout-verify`
// (src/cli/studio/studio_corpus.cpp). Contract: specs/913-mg-913-studio-corpus-census-and-read/contracts/corpus-cli.md.
//
// Error codes: corpus.source (unknown kind, duplicated id, missing path or file, wrong schema), corpus.conflict
// (a differing duplicate), corpus.io (unreadable file), corpus.parse (a JSON file that does not parse),
// corpus.unredacted (a canary in a read field), corpus.holdout_record (malformed seal or unseal record),
// corpus.holdout_path (a root or path naming the sealed holdout folder or its backup: refused before any read).
// Messages are corpus.py's (without its "corpus: refused: " / "taxonomy: refused: " prefixes).
//
// MG-1022 (Round 8 F07-4): the research inputs that used to default to files under docs/ (the prompt sets, the
// preregistration record, the evidence-build record, the P1 results file) are parameters the caller gives; nothing
// here names a docs path. Input paths are UTF-8, absolute or relative to the working folder, as --sources is.
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::analysis::corpus {

inline constexpr const char* kSourcesFile = "scripts/experiments/corpus_sources.json";
inline constexpr const char* kRegistryFile = "resources/mgl/diagnostics.json";
inline constexpr const char* kHoldoutDir = "tests/fixtures/r6/holdout";

// The loaded corpus (corpus.py class Corpus after read()).
struct Corpus {
    std::filesystem::path root;  // absolute, normalised
    Json cfg;                    // the source list
    std::map<std::string, Json> byId;                                // identity -> record
    std::map<std::string, std::pair<Json, std::string>> raw;          // identity -> (raw source row, file)
    std::map<std::string, std::int64_t> dupCounts, uncertain;         // per source id
    std::map<std::string, std::map<std::string, std::string>> files;  // source id -> {relpath: sha256}
    std::map<std::string, std::string> metadata;                      // relpath -> sha256
    std::vector<std::string> mismatches;
    std::vector<Json> offlineReportCells;  // prompt values
    std::vector<Json> mg286Prompts;        // prompt values (a set in corpus.py; duplicates are harmless)
    std::vector<std::pair<std::string, Json>> sources;  // source id -> source entry, in list order
    std::vector<Json> records;                          // ascending by identity (byte order)
};

// Refuses (corpus.holdout_path) a path whose text names out/r6-holdout or the holdout backup folder.
Status holdoutGuard(const std::string& path);

// corpus.py load(root, sources_path): sourcesPath empty = <root>/scripts/experiments/corpus_sources.json.
Result<Corpus> load(const std::string& root, const std::string& sourcesPath = {});
// corpus.py census() (schema midigenesis.r6.corpus_census.v1).
Json census(const Corpus& c);
// The records of one kind and/or source (empty = any), in record order.
std::vector<Json> recordsOf(const Corpus& c, const std::string& kind, const std::string& source);
// json.dumps(v, sort_keys=True, indent=1, ensure_ascii=False) + "\n": the corpus.py file text (census, taxonomy,
// sidecars).
std::string fileText(const Json& v);
// The top-level keys whose values differ between two documents (corpus.py census --check).
std::vector<std::string> differingKeys(const Json& a, const Json& b);

// ---- prompt attributes, rule r6-attr-1 (check only: the sidecars are frozen) ----
struct AttributesCheck {
    bool equal = true;
    std::vector<std::string> reasons;  // corpus.py's wording
    Json sidecars = Json::array();     // [{file, sha256_lf, pin, rows}]
    std::map<std::string, std::string> texts;  // sidecar relpath -> regenerated text
};
// The research inputs of the sidecars (MG-1022: given, never defaulted).
struct AttributeInputs {
    std::string tuningPrompts;    // the tuning prompt set (JSON with a prompts array)
    std::string holdoutPrompts;   // the holdout prompt set
    std::string preregistration;  // the preregistration record holding holdout_sha256
};
// The two sidecars regenerated under `root` from the given inputs and compared with the files and the pins of the
// source list. Each sidecar's source_file is the input's path relative to root in POSIX form (its absolute POSIX form
// when it lies outside root). An empty input is corpus.source.
Result<AttributesCheck> checkAttributes(const std::string& root, const AttributeInputs& inputs,
                                        const std::string& sourcesPath = {});
// prompt_attributes(p) of one prompt object {id, text, hints}.
Json promptAttributes(const Json& prompt);

// ---- MGL diagnostic taxonomy (MG-739) ----
// registryPath empty = its default under root; p1Path is the P1 results file or "none" (no P1 rows); an empty p1Path
// is corpus.source (MG-1022: no default).
Result<Json> taxonomy(const std::string& root, const std::string& sourcesPath, const std::string& registryPath,
                      const std::string& p1Path);
std::string taxonomyMarkdown(const Json& doc);

// ---- holdout seal verification (MG-776), read-only ----
// The three read-only git queries corpus.py runs once an unseal record exists. Errors become corpus.io (exit 3).
class GitQuery {
public:
    virtual ~GitQuery() = default;
    // `git log --diff-filter=A --format=%H -- <path>`: the commits that added the path, newest first.
    virtual Result<std::vector<std::string>> addedCommits(const std::string& path) = 0;
    // `git status --porcelain -- <path>` output.
    virtual Result<std::string> statusPorcelain(const std::string& path) = 0;
    // `git merge-base --is-ancestor <a> <b>` exit code 0.
    virtual Result<bool> isAncestor(const std::string& a, const std::string& b) = 0;
};
// corpus.py holdout_verify(root): schema midigenesis.r6.holdout_check.v1 with one of the seven outcomes. Errors:
// corpus.io (unreadable sealed.sha256), corpus.holdout_record (malformed sealed.sha256 or unseal.json), corpus.source
// (an empty evidenceBuildPath). evidenceBuildPath is the evidence-build record (MG-1022: given, never defaulted); it
// is read only once an unseal record exists.
Result<Json> holdoutVerify(const std::string& root, const std::string& evidenceBuildPath, GitQuery& git);

}  // namespace mg::analysis::corpus
