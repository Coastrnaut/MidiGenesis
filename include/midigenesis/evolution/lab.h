#pragma once
// Algorithm discovery lab (MG-095): proposal -> implementation -> test -> batch audition -> revision -> review ->
// promotion. Strategies are compiled C++ only; the lab never loads or executes generated code at runtime.
// Promotion emits a manifest for a human-reviewed source change; it never mutates the builtin catalog.
#include <map>
#include <string>
#include <vector>

#include "midigenesis/analysis/analysis.h"
#include "midigenesis/generators/math.h"

namespace mg::lab {

enum class Stage { Proposed, Implemented, Tested, Auditioned, Revised, Reviewed, Promoted };
std::string stageName(Stage s);

struct ValidationReport { bool passed = false; std::vector<std::string> failures; std::string fingerprint; };
struct AuditionReport { int candidates = 0; double meanNotes = 0; double meanScaleAlignment = 0; double meanMotifRecurrence = 0; double seconds = 0; bool withinBudget = true; };
struct Record {
    std::string id, description, provenance;
    Stage stage = Stage::Proposed;
    int revision = 0;
    bool testedAtRevision = false, auditionedAtRevision = false;
    std::string reviewer;
    bool approved = false;
    std::vector<std::string> history;
    ValidationReport validation;
    AuditionReport audition;
};

class DiscoveryLab {
public:
    Status propose(const std::string& id, const std::string& description, const std::string& provenance);
    Status implement(const std::string& id, gen::StrategyInfo info, gen::StrategyFn fn);
    Result<ValidationReport> test(const std::string& id);
    Result<AuditionReport> audition(const std::string& id, int candidates = 100, double budgetSeconds = 120.0);
    Status revise(const std::string& id, const std::string& note, gen::StrategyFn newFn);
    Status review(const std::string& id, const std::string& reviewer, bool approved, const std::string& notes);
    Result<Json> promote(const std::string& id);  // promotion manifest for a manual catalog change
    Result<Record> record(const std::string& id) const;
    static constexpr bool executesGeneratedCode() { return false; }

private:
    std::map<std::string, Record> records_;
    gen::GeneratorRegistry registry_;
    std::map<std::string, gen::StrategyFn> fns_;
    std::map<std::string, gen::StrategyInfo> infos_;
    Record* find(const std::string& id);
};

// Example lab algorithm used to demonstrate the full workflow.
gen::StrategyInfo goldenAngleInfo();
gen::StrategyFn goldenAngleFn();

}  // namespace mg::lab
