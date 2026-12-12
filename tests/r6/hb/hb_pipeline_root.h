// MG-970 (Round 7 HB): a planted pipeline root, the C++ counterpart of tests/r6/pipeline/orchestrator/pipeline_plant.py
// (Pipeline) and tests/r6/runner/plant.py (Planted). A temporary tree laid out like the repository: the selected
// entries of a fixture entries.md with their Index hashes filled, the fixture analyses, the claim-table rules, the
// validated methods, the fixture manifest, a frozen file written by the `mg_evidence freeze write` subprocess (setup
// only, never an expected value), copies of the studio CLIs under bin/release, an optional planted evidence-build
// record, the evidence registry and a scratch git commit. Nothing here touches the repository.
#pragma once

#include "hb_evidence.h"

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace mgtest {
class ScopedTempDir;
}

namespace hb {

using Deps = std::map<std::string, std::vector<std::string>>;

struct PlantOptions {
    bool evidenceBuild = false;  // write docs/lab/engineering/rounds/round6/evidence-build.json from the CLI version
    bool git = true;             // commit the planted tree
    bool bins = true;            // copy the studio CLIs under bin/release
    // Fixture folder (entries.md, analyses/) relative to the source root.
    std::string fixtures = "tests/r6/pipeline/orchestrator/fixtures";
    // Overrides of the evidence-build record: "release.<field>" or a top-level field -> JSON value.
    std::map<std::string, mgh::JsonValue> recordOverrides;
};

class PipelineRoot {
public:
    PipelineRoot(const Bins& bins, std::vector<std::string> ids, Deps deps = {}, PlantOptions opt = {});
    // MG-1200: adopts a copy of an already planted root (`templateRoot`, the `root` folder of an earlier planting)
    // instead of planting: the copy goes into a new unique temporary folder (file modification times kept), is refused
    // when the template holds an absolute .git path (a worktree `.git` file, objects/info/alternates), and must match
    // the template's freeze manifest hash (sha256 of scripts/experiments/frozen.json) and `git rev-parse HEAD`;
    // otherwise error() names the difference. The copy is owned and removed like a planted root.
    static std::unique_ptr<PipelineRoot> adoptCopy(const Bins& bins, const fs::path& templateRoot);
    // MG-1200: copies root() to `to` (modification times kept); false and `error` on failure.
    bool copyRootTo(const fs::path& to, std::string& error) const;
    // MG-1200: sha256 of scripts/experiments/frozen.json under `root` ("" when missing).
    static std::string freezeManifestHash(const fs::path& root);
    ~PipelineRoot();
    PipelineRoot(const PipelineRoot&) = delete;
    PipelineRoot& operator=(const PipelineRoot&) = delete;

    bool ok() const { return error_.empty(); }
    const std::string& error() const { return error_; }
    const fs::path& tmp() const { return tmp_; }
    const fs::path& root() const { return root_; }
    fs::path binRoot() const { return tmp_ / "bin"; }
    // The folder of the studio CLI the test was given (the old harness's dev_bin).
    fs::path devBin() const;

    // The registry generated for the planted entries (schema midigenesis.r6.evidence_registry.v1).
    mgh::JsonValue registry() const;
    // Writes `pyDumps(reg) + "\n"` under the root (default scripts/experiments/evidence_registry.json).
    fs::path writeRegistry(const mgh::JsonValue& reg,
                           const std::string& rel = "scripts/experiments/evidence_registry.json") const;
    bool commit(const std::string& message = "planted");
    // `git <args>` in the root with the fixed identity and dates.
    mgh::RunResult git(const std::vector<std::string>& args) const;
    // `mg_evidence <args> --root <root>` in tmp() (or cwd).
    EvidenceRun run(const std::vector<std::string>& args, const fs::path& cwd = {}) const;
    // The runner `python -I run_experiment.py <args> --root <root>` in tmp().
    EvidenceRun runner(const std::vector<std::string>& args, double timeoutSeconds = 600.0) const;
    const Bins& bins() const { return bins_; }

private:
    struct AdoptTag {};
    PipelineRoot(const Bins& bins, AdoptTag);
    void plant();
    const Bins& bins_;
    std::vector<std::string> ids_;
    Deps deps_;
    PlantOptions opt_;
    std::unique_ptr<mgtest::ScopedTempDir> dir_;
    fs::path tmp_;
    fs::path root_;
    std::string entriesText_;
    std::string error_;
};

// fixtures entries.md text (CRLF normalized) with only the given entries (Index rows and sections), as
// pipeline_plant.entries_subset.
std::string entriesSubset(const std::string& text, const std::vector<std::string>& ids);
// {Exx: text from its `## Exx` line up to the next `## ` line, trailing newlines removed}, as freeze.entry_texts.
std::map<std::string, std::string> entryTexts(const std::string& text);
// A copied executable's file name: the given base name plus the source's extension (".exe" on Windows).
std::string exeName(const std::string& base, const fs::path& source);

// The three-entry root of the resume and bundle tests: E81, E82 and E83 (after E81 and E82).
std::unique_ptr<PipelineRoot> three(const Bins& bins, PlantOptions opt = {});

}  // namespace hb
