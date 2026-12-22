#pragma once
// MG-3790: a song spec in words and numbers, checked before any plan is written, and a plan checked against its spec. Contract:
// specs/3790-mg-3790-engine-register-plan-rules/contracts/song-spec.md. The prompts are texts of the catalogue (prompt_kit.h);
// nothing here sends anything. Part of mg_core: no Qt, no network, deterministic.
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"

namespace mg::orch {

inline constexpr const char* kSongSpecSchema = "mg.song_spec/1";

struct SpecSection {
    std::string name, type;
    int bars = 0;
    double energy = 0.0;
    std::string textureChange;
};
struct SpecHarmony {
    std::string sectionType, loop;
    int bars = 4;
};
struct SpecPart {
    std::string name, role, engine;  // engine "THEME": the plan writes a theme for this part
    std::string low, high;           // the register as pitch names; empty for drums and percussion
    std::optional<int> program;
};
struct SongSpec {
    std::string title, preset, key, meter, hookWords;
    std::vector<std::string> mood;
    int tempo = 0;
    std::vector<SpecSection> form;
    std::vector<SpecHarmony> harmony;
    std::vector<SpecPart> parts;
    Json source;  // the object that was read
};

struct SpecFinding {
    std::string rule;   // "spec.section_length", "plan.spec.follow", ...
    std::string where;  // "form[2].bars", "TRACK BASS", ...
    std::string found, required;
};

struct SongSpecReading {
    std::optional<SongSpec> spec;  // empty when the format is wrong
    std::vector<SpecFinding> findings;
};
SongSpecReading readSongSpec(std::string_view json);

// The rules of a spec. `engineLimits` false leaves out what the engines need (the state before this feature; for the test).
std::vector<SpecFinding> checkSongSpec(const SongSpec& spec, bool engineLimits = true);

// One line for each engine of the spec: "- bass_octave: at least 1 bar, register at least 12 semitones" or "...: not measured".
std::string specEngineLimits(const SongSpec& spec);

// The rules that a plan can break, in the order of the 7 plan rules of the prompt plan.from_spec.system.
const std::vector<std::string>& planSpecRules();
// Empty: the plan is what the spec asks for. A plan that validation refuses has findings plan.spec.invalid.
// `promptVersion` is the version of plan.from_spec.system that asked for the plan: 1 forbids FOLLOW, VARIATION, DEVELOPMENT and
// ENERGY ... TO; 2 (MG-3950) only FOLLOW TRACK and FOLLOW on a track with an ENGINE.
std::vector<SpecFinding> checkPlanAgainstSpec(const SongSpec& spec, std::string_view plan, int promptVersion = 1);

struct PromptTexts {
    std::string system, user;
};
PromptTexts songSpecPrompt(std::string_view brief);
inline constexpr int kPlanFromSpecVersionLast = 2;
PromptTexts planFromSpecPrompt(const SongSpec& spec, int promptVersion = 1);
// The repair turn for the findings of a spec (toPlan false) or of a plan.
std::string specRepairPrompt(const std::vector<SpecFinding>& findings, bool toPlan);

std::string formatSpecFinding(const SpecFinding& f);  // "rule | where | found | required"
Json specFindingsJson(const std::vector<SpecFinding>& findings);

}  // namespace mg::orch
