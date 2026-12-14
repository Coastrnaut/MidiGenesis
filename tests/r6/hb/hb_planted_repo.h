// MG-971 (the platform plan HB): planted git repositories for the evidence-build checks, the C++ counterpart of
// tests/r6/evidence_build/planted.py: a `main` branch with commits touching chosen paths, a planted ledger whose MG-769
// entry has N predecessors with gated revisions, the freeze-preconditions and parser-inputs records, and planted
// evidence-build records shaped as specs/769 data-model.md says. Product-free; git runs as a subprocess.
#pragma once

#include "hb_evidence.h"

#include <map>
#include <optional>
#include <string>
#include <vector>

namespace hb {

extern const char* const kRecord;         // docs/lab/engineering/rounds/round6/evidence-build.json
extern const char* const kPreconditions;  // docs/lab/engineering/rounds/round6/evidence-build-preconditions.json
extern const char* const kParserInputs;   // docs/lab/engineering/rounds/round6/parser-inputs.json
extern const char* const kLedger;         // .autonomy/ledger.json
const std::vector<std::string>& laterIds();  // MG-890, MG-891, MG-894, MG-895
const std::map<std::string, std::vector<std::string>>& configClis();  // release, core-release, fp-fast-probe

class PlantedRepo {
public:
    PlantedRepo(const fs::path& scratch, const std::string& name);
    const fs::path& root() const { return root_; }
    bool ok() const { return error_.empty(); }
    const std::string& error() const { return error_; }
    void write(const std::string& rel, const std::string& text) const;
    void writeJson(const std::string& rel, const mgh::JsonValue& doc) const;  // pyDumps + "\n"
    std::string commit(const std::map<std::string, std::string>& files = {}, const std::string& msg = "planted");
    std::string head() const;
    std::string sideCommit(const std::string& branch = "side");
    mgh::RunResult git(const std::vector<std::string>& args) const;

private:
    fs::path root_;
    std::string error_;
};

std::vector<std::string> preds(int n);  // MG-601 .. MG-(600+n)
// A ledger whose MG-769 lists `ids`; revisions[id] is its source_revision (absent: null), states[id] its state
// (default pass); `extra` adds ids that are not predecessors.
mgh::JsonValue ledger(const std::vector<std::string>& ids, const std::map<std::string, std::string>& revisions,
                      const std::map<std::string, std::string>& states, const std::vector<std::string>& extra);
mgh::JsonValue preconditions(const std::vector<std::string>& ids);
mgh::JsonValue parserInputs(const std::string& mergeCommit, const std::string& tempo = "merged");
mgh::JsonValue config(const std::string& name, const std::string& commit);
// A complete planted evidence-build record for `commit`.
mgh::JsonValue record(const std::string& commit, std::vector<std::string> checkedIds, const std::string& revision);

mgh::JsonValue jbool(bool b);
mgh::JsonValue jnull();

}  // namespace hb
