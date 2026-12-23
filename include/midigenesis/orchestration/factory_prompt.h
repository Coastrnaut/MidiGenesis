#pragma once
// MG-3654 (owner decisions 195 and 200, song factory item 2): the prompt sheet and the assembly of one song's request,
// Qt-free. A sheet (mg.factory.sheet/1) pins the system text, the template, the format guide and the example chart for
// one dialect and chart version. assemblePrompt fills the template's slots with the brief and the generated lane,
// scale, metre and tuning text, and hashes every part (mg.factory.prompt/1). Nothing here sends or touches a file;
// MG-3589 Create (ai::buildVerbRequest) is not changed.
// Contract: specs/3654-mg-3654-factory-prompt/contracts/cli.md and data-model.md.
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/orchestration/factory_brief.h"

namespace mg::factory {

inline constexpr const char* kSheetSchema = "mg.factory.sheet/1";
inline constexpr const char* kPromptSchema = "mg.factory.prompt/1";
inline constexpr std::size_t kMaxSystemBytes = 24000;   // the CLI system-text limit on the command line
inline constexpr std::size_t kMaxUserBytes = 400000;    // the route limit (kRouteLimitBytes)

// MG-3667: a named twist text, and the rule that gives each brief one variant (or "none").
struct Variant {
    std::string id;
    std::string text;
};
struct VariantRule {
    std::string rule;           // "" (no variants) | mod | seeded
    int divisor = 0;            // mod: 1-64
    std::vector<std::string> map;  // mod: divisor entries, each a variant id or "none"
    int noneWeight = 0;         // seeded: 0-64
};
inline constexpr std::size_t kMaxVariantBytes = 4000;

struct PromptSheet {
    std::string id;
    int version = 1;
    std::string dialect;       // funk | industrial
    int chartVersion = 1;      // 1 legacy (no CHART line), 2, 3
    std::string placement = "system";  // system | user
    std::string system;
    std::string templ;
    std::string format;
    std::string example;
    std::vector<Variant> variants;  // MG-3667: optional; written to JSON only when present
    VariantRule assign;
    std::string name() const { return id + "@" + std::to_string(version); }
};

// The allowed slot names, without the angle brackets.
const std::vector<std::string>& sheetSlots();  // BRIEF FORMAT EXAMPLE LANES SCALE METRE TUNING

// FR-002: the six built-in sheets (written for the product), in a fixed order.
const std::vector<PromptSheet>& builtinSheets();
// MG-3654 amendment 001 (owner decision 206): the legacy format guides the earlier harness used, embedded byte for
// byte from resources/factory/guides (sha256 in resources/MANIFEST.json). One sheet per guide, "<dialect>-guide-<tag>@1",
// chart 1 (legacy form): the built-in legacy sheet of its dialect with the guide as its format text. Guides only: no
// songs, replies or full prompts. Fixed order (by manifest id).
struct LegacyGuide {
    std::string id;       // the manifest id, factory.guide.<tag>
    std::string dialect;  // funk | industrial
    std::string text;     // the guide (LF line endings)
    std::string sha256;   // of text
};
const std::vector<LegacyGuide>& legacyGuides();
const std::vector<PromptSheet>& legacyGuideSheets();
// MG-3654 amendment 004: the harness sheets, the legacy arm's byte lock. Each sends exactly what the earlier harness
// sent for the 400 songs' main runs, from embedded manifest rows (kind factory.harness): the system text (the pin minus
// its final LF, as `--system-prompt "$(cat system.txt)"` sent it), the template (the pin: the stripped template and one
// LF, as make_prompts.py appended), the guide (the pin minus its final LF) and the example (the pin, already the
// stripped send form). "funk-harness-used-001-200@1": funk system 557edda8, template fadea27c, guide funk-used-001-200,
// example af453660. "industrial-harness-1212@1": industrial system 1ee6769d, template c1c4fd74 (pool form), guide
// industrial-1212, example 1957246d. The BRIEF slot is the brief block as for any sheet.
const std::vector<PromptSheet>& harnessSheets();
bool isHarnessSheet(const PromptSheet& s);  // one of harnessSheets() by id, version and every text
// The embedded text of a factory.guide or factory.harness manifest row by id (LF bytes); empty when not embedded.
std::string embeddedText(std::string_view manifestId);
// A sheet set for factory sheets: "fresh" (builtinSheets), "legacy" (legacyGuideSheets), "harness" (harnessSheets) or
// "all" (fresh, then legacy; harness sheets are listed only by name); factory.sheet_set for another name.
Result<std::vector<PromptSheet>> sheetSet(std::string_view name);

// A built-in, legacy-guide or harness sheet by "id@version"; factory.sheet_schema when unknown.
Result<PromptSheet> findSheet(std::string_view name);

Json sheetToJson(const PromptSheet& s, bool withHash = true);
std::string sheetHash(const PromptSheet& s);  // sha256 of sheetToJson(s, false).dump()
// Errors: factory.sheet_schema (missing field, wrong type, CR in a text, sha256 mismatch), then validateSheet's.
Result<PromptSheet> sheetFromJson(const Json& j);
// FR-007: factory.sheet_dialect, factory.sheet_slot, factory.sheet_too_long, factory.sheet_schema (id or version).
Status validateSheet(const PromptSheet& s);

// FR-004 generated parts (each ends with one LF).
std::string briefBlock(const FactoryBrief& b);

// MG-4204: what a request text asks for: its "Tempo: N bpm (felt)" line (either tempo text) directly followed by its
// "Metre: X" line. No such pair, or two pairs with different values: nullopt. requestSha256 is the text's hash.
struct AskedTempo {
    int felt = 0;
    std::string metre;
    std::string requestSha256;
};
std::optional<AskedTempo> askedTempoOf(std::string_view request);
std::string laneText(std::string_view dialect);
std::string scaleText(const FactoryBrief& b);
std::string metreText(const FactoryBrief& b);
std::string tuningText(const FactoryBrief& b, std::string_view dialect);

// MG-3667: the variant id for one brief ("none" or a variant id); "" when the sheet has no variants.
// factory.sheet_variant for a mod-rule sheet and a single brief (number 0).
Result<std::string> chooseVariant(const PromptSheet& sheet, const FactoryBrief& brief);

struct AssembledPrompt {
    std::string system;  // the text sent as the system prompt (empty with placement "user")
    std::string user;
    Json manifest;       // mg.factory.prompt/1 with its sha256
};
// FR-005..FR-007. Errors: the sheet's own, factory.sheet_profile, factory.sheet_too_long.
Result<AssembledPrompt> assemblePrompt(const PromptSheet& sheet, const FactoryBrief& brief);

// MG-3654 amendment 004, X1 (the continuity re-assembly of the 400): the BRIEF slot holds the song's brief exactly as it
// was sent, never one regenerated from the pool, and its sha256 must equal the per-song hash recorded in amendment 004.
// `text` is the sent brief (from the song's sent prompt) or, when no sent text is given, the regenerated brief block
// minus its final LF (the harness sent stripped briefs); sent tells which. Only a harness sheet re-assembles (R2 and new
// legacy-arm runs use fresh briefs and plain assemblePrompt). The manifest gains "continuity": {"mode": "x1",
// "brief_source": "sent" | "regenerated", "brief_sha256"}. Errors: factory.continuity_brief (not a harness sheet, a
// malformed recorded hash, or a brief whose sha256 differs from the recorded one), then assemblePrompt's.
// Amendment 005: X1 also takes the song's recorded twist type (0 = none, 1-3 = the industrial harness twists of
// industrial/cli/twists.py, pinned as factory.harness.industrial-twist-K) and inserts the pinned block exactly where the
// harness did: right before the one "HOW TO WORK" line. A twist needs the industrial harness sheet and exactly one
// "HOW TO WORK" (factory.continuity_brief otherwise); the manifest's continuity gains "twist" and "twist_sha256".
// Outside X1 a harness sheet refuses any twist block in its assembled text (factory.harness_twist): R2 and new
// legacy-arm runs send none.
struct ContinuityBrief {
    std::string text;
    bool sent = false;
    std::string recordedSha256;
    int twist = 0;
};
inline constexpr const char* kHarnessTwistMarker = "ONE TWIST FOR THIS SONG";
Result<AssembledPrompt> assembleContinuity(const PromptSheet& sheet, const FactoryBrief& brief, const ContinuityBrief& x1);

}  // namespace mg::factory
