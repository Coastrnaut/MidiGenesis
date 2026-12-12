#pragma once
// Prompt kit in the product (MG-625, research EP-23). Contract:
// specs/625-mg-625-prompt-kit-in-the-product/contracts/prompt-kit.md.
// One versioned catalogue of the product's model prompts: every entry has an id, a version, the lab file it was taken
// from (docs/lab/prompt-kit/, project-authored) or the feature that wrote it, its text and a SHA-256 of the text. Older
// versions stay so recorded requests remain explainable (v1 = the MG-593 plan prompt and repair wording, the MG-202
// melody hook prompt). Templates use {{NAME}} placeholders and render strictly. The module also builds the requests of
// the critic MGL diff (K6), album bible (K1), track list (K2) and pairwise judge (K7) and checks a critic diff reply.
// Part of mg_core: no Qt, no I/O, no network; nothing here contacts a provider.
#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/ai/provider.h"
#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"

namespace mg::orch {

struct PromptEntry {
    std::string id;         // e.g. plan.system
    int version = 1;
    std::string purpose;    // one line
    std::string labSource;  // docs/lab/prompt-kit/<file> or the feature that wrote it (MG-593, ...)
    std::string text;
    std::string hash() const;  // SHA-256 hex of the UTF-8 text
};

// Ordered by id, then version. (id, version) is unique.
const std::vector<PromptEntry>& promptCatalogue();
// version 0 = the newest version of the id; nullptr when absent.
const PromptEntry* findPrompt(std::string_view id, int version = 0);
// MG-1018 (R8F07-AC03): strict lookup. An unknown id or version is the error orch.prompt.unknown ("unknown prompt <id>
// v<version>", "newest" for 0); no fallback text is ever produced. The product's own prompt renders use it.
Result<const PromptEntry*> requirePrompt(std::string_view id, int version = 0);
// requirePrompt, then renderPrompt.
Result<std::string> renderPromptById(std::string_view id, int version, const std::map<std::string, std::string>& values);
// [{id, version, purpose, labSource, hash, bytes, placeholders}]
Json promptCatalogueJson();
// Placeholders of a text ({{NAME}}, NAME = A-Z 0-9 _), sorted and unique.
std::vector<std::string> promptPlaceholders(std::string_view text);
// Fills every placeholder. Errors: orch.prompt.missing_value (a placeholder without value), orch.prompt.unknown_value
// (a value without placeholder); the message names it. Values are inserted literally (never re-expanded).
Result<std::string> renderPrompt(const PromptEntry& entry, const std::map<std::string, std::string>& values);

// ---------------- songwriter guide (MG-628, research EP-18) ----------------
// Contract: specs/628-mg-628-songwriter-guide-in-role-prompts/contracts/songwriter-prompts.md.
inline constexpr int kRolePromptVersionHistorical = 1;  // role.commentary.system v1 (the MG-206 inline text)
inline constexpr int kRolePromptVersionGuide = 2;       // v1 plus the part excerpt songwriter.role.<role>
// The generation specialists with a part excerpt: form_specialist, melody_specialist, bass_specialist,
// rhythm_specialist, orchestrator.
const std::vector<std::string>& songwriterGuideRoles();
// Newest songwriter.role.<role> entry; nullptr for roles without one.
const PromptEntry* songwriterRoleExcerpt(std::string_view role);
// The commentary system prompt: role.commentary.system v2 with the excerpt when `guideRole` has one, else v1 (also the
// fallback if rendering fails). v1 equals the earlier inline text byte for byte.
std::string roleCommentarySystem(std::string_view roleTitle, std::string_view guideRole = {});
// The planner system prompt of a plan prompt version. 1 and 2: plan.system vN, a blank line, mgl::modelReference()
// (unchanged since MG-625). 3: plan.system v3, songwriter.guide, mgl::modelReference() and
// mgl.reference.songwriting. Any other value: version 2.
std::string composedPlanSystemPrompt(int version);

// Engines and constructs the plan prompt tells the model to avoid (lab K3/K4, engine cookbook, songs trials).
const std::vector<std::string>& planAvoidEngines();
const std::vector<std::string>& planUnrealisedConstructs();

// One chord slot of the melody role: the chord sounding at a beat (MG-625 chords per beat, lab K5).
struct MelodyChordSlot {
    int bar = 1;   // 1-based
    int beat = 1;  // 1-based
    std::string symbol;
    std::vector<int> pitchClasses;
    bool operator==(const MelodyChordSlot&) const = default;
};
// Strong beats: beat 1, and beat 3 of bars with 4 or more beats (the MG-614 guard-fact rule).
bool isStrongBeat(int beat, int beatsPerBar);
// "bar 1 beat 1 (strong): Am (A C E)" one line per slot; sharps spelled unless `flats`.
std::string formatChordSlots(const std::vector<MelodyChordSlot>& slots, int beatsPerBar, bool flats = false);

// ---------------- critic MGL diff (K6) ----------------
inline constexpr const char* kCriticDiffSchema = "mg.critic.mgl_diff/1";
inline constexpr std::size_t kMaxCriticDiffChanges = 3;
struct CriticFact {
    std::string id;    // F1, F2, ...
    std::string text;  // what was measured, where, and the band
    bool flagged = true;  // outside its band ("!")
};
struct CriticDiffChange {
    std::string op;         // replace | add | remove
    std::string statement;  // KEYWORD NAME: TRACK x | THEME x | HARMONY x | SECTION x
    std::string newText;    // full statement (absent for remove)
    std::vector<std::string> evidence;  // fact ids
    std::string expected;
};
struct CriticDiffCheck {
    bool ok = false;
    std::vector<CriticDiffChange> changes;
    std::vector<std::string> reasons;  // why the reply was not accepted
};
ai::StructuredRequest criticDiffRequest(std::string_view planMgl, std::string_view revision, const std::vector<CriticFact>& facts,
                                        const std::vector<std::string>& locks, const std::string& model, int maxTokens);
// Checks shape, count, base revision, statement existence (replace/remove), new-text key, cited facts (exist and
// flagged) and locks (no change to a locked statement or name). Never applies anything.
CriticDiffCheck checkCriticDiff(const Json& reply, std::string_view planMgl, std::string_view revision, const std::vector<CriticFact>& facts,
                                const std::vector<std::string>& locks);

// ---------------- album and judge (K1, K2, K7) ----------------
inline constexpr const char* kAlbumBibleSchema = "mg.album.bible/1";
inline constexpr const char* kTrackListSchema = "mg.album.track_list/1";
inline constexpr const char* kJudgeSchema = "mg.judge.pairwise/1";
ai::StructuredRequest albumBibleRequest(std::string_view albumBrief, int tracks, std::string_view moodWords, const std::string& model,
                                        int maxTokens = 2048);
ai::StructuredRequest trackListRequest(std::string_view bibleJson, std::string_view formTemplates, const std::string& model,
                                       int maxTokens = 2048);
struct JudgeRun {
    ai::StructuredRequest request;
    std::string firstLabel, secondLabel;  // as shown in this run
    bool swapped = false;                 // true: the first shown version is B
};
// Run 1 shows (A, B), run 2 shows (B, A); both runs use different random two-character labels (seeded).
std::array<JudgeRun, 2> pairwiseJudgeRequests(std::string_view brief, std::string_view factsA, std::string_view factsB, std::uint64_t labelSeed,
                                              const std::string& model, int maxTokens = 512);

}  // namespace mg::orch
