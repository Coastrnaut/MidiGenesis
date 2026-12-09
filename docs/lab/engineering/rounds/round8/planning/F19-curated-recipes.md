# R8F19 planning note: curated first-song recipes and strategy lifecycle (initial interface)

Status: static planning, no MG ids yet. Group G3, slot-5, branch round8/plan-g3-f19.
Source: round8-master-plan.md §3.2-3.4, §5.1.1, §5.4 KIT-06, §6 R8F19, §6.2 "F19 acceptance references", §11 G3.
Code facts below are read at e2e2415c6 (round8/integ, cut from main e0315191c).

## 1. Scope

Plan handle: "Start with §3 pop-first slice and actual current default output ... curate small genre/use-case recipes
over existing stable strategies ... Retain working experimental access, version recipe, compatibility and evidence
levels." Entry: F06, F46 foundation, F13/17/18 as applicable for richer recipes. G3 rule: split the **initial
interface** from the **richer recipe** work to avoid the F18/F19 cycle (F18 entry needs "F19 initial recipe/interface").

Acceptance references (master plan §6.2):

| AC | Short form | Lands in |
|---|---|---|
| R8F19-AC01 | Stable ID: legacy project with experimental strategy loads after curation; unknown id refused, no hidden replacement | initial interface |
| R8F19-AC02 | Role specificity: promotion scoped to use case, no universal score | initial types; evidence later (F46) |
| R8F19-AC03 | Recipe: role/range/tempo constraints validated; invalid pairing refused; manifest/MIDI | initial interface |
| R8F19-AC04 | Evidence grade: technical-only pass never claims listening; stale evidence blocks promotion | initial types; decisions later |
| R8F19-AC05 | Retirement: suspected duplicate with external caller retained until migration approved; no deletion to meet a count | richer (audit) |
| R8F19-AC06 | Version change: paired old/new output, intentional difference, weak evidence demotes | richer (needs F46 KIT-06) |

Shared execution: R8F41-AC05 (preset, human evidence level) shares AC04 and keeps its own assertion.

Out of scope now: new genres or controls before POP-06 (scope guard §3.3); any count quota; deleting strategies.

## 2. Current-code facts (file:line)

Strategies today:
- `include/midigenesis/generators/math.h:26` `StrategyInfo` {id, name, version, category, roles, description,
  provenance, params, seedPolicy}. No lifecycle, use case or evidence field.
- `math.h:66` `StrategyInput` {form, ctx, role, startBar, bars, low, high, params}. No other-role events (F18 gap).
- `math.h:99` `GeneratorRegistry`: `add`, `setEnabled`, `declareSeedPolicy`, `info`, `list(includeDisabled)`, `run`,
  `builtin()`. `enabled` is the only availability flag.
- `src/generators/math_engines.cpp:96` `run`: `registry.unknown`, `registry.disabled`, `registry.unknown_param`,
  `registry.param_range`, `registry.bad_input`; substream is named by **id only** (line 105), so a version bump keeps the
  random stream.
- `src/generators/catalog.cpp:86` `builtin()`; `catalog.cpp:235` `registerBuiltinStrategies`, which calls family
  registrars (MG-222..249 at `catalog.cpp:899-926`). README counts 292 strategies; `catalog_integration.h:13` keeps the >=250 target.
- `catalog.cpp:394` the only explicit `version = 2` (a drum engine). Every other strategy is version 1.

Presets and the first-song path today:
- `include/midigenesis/generators/song.h:13` `RoleSpec` {role, strategy, instrument, minEnergy, name};
  `song.h:21` `GenrePreset` (tempo range/default, key, form, grammar, barsPerChord, roles, groove, humanize);
  `song.h:50` `ComposeRequest` (preset, tempo, key, meter, form, sections, roles, strategyOverride, roleParams, seed,
  humanize); `song.h:75` `composeSong`.
- `src/generators/song.cpp:76` `findPreset` (historical presets, then MG-250 profiles); `song.cpp:106` `composeSong`;
  roles resolved and strategy ids checked at `song.cpp:155-169` (`song.unknown_strategy`, `song.role_unavailable`);
  role loop `song.cpp:231`; groove and humanize `song.cpp:323-336`.
- `src/generators/genre_profiles.cpp:349` the MG-635 `pop` profile: C major, 112 default (96-124), one chord per bar,
  roles Drums `drums_rock`, Bass `bass_root_fifth`, Piano `comp_broken`, Pad `pad_voice_led` (minEnergy 0.45), Lead
  `motif_repetition`; form intro..outro of 136 bars. Its bands come from `.autonomy/evidence/MG-635`.
- `src/generators/preset_alias.cpp` / `preset_alias.h:37` prompt word to preset, announced fallback
  `progressive_trance`.
- `src/composer/quickstart.cpp` / `quickstart.h:36` `QuickStartDraft` holds a `SongBrief` and an offline provider by
  default; it does not name a preset or recipe.

Stored strategy ids:
- `include/midigenesis/core/score.h:57` `Track::engine` (serialized at `src/core/score.cpp:173`, read at `:351`, no
  check on load).
- `src/export/package.cpp:523-551` reproducibility manifest: build, catalog size + sha256, request, engines,
  lineage (`Composition::metadata["lineage"]`, `score.h:130`).
- MGL ENGINE cells refuse unknown ids (`mgl.sem.unknown_engine`, see `src/cli/studio_mgl.cpp:371`).
- **Hidden replacement exists today**: `src/generators/edit.cpp:144` regional regeneration uses the track's stored
  engine only if the registry contains it, else silently swaps in `drums_rock` / `bass_root_fifth` / `contour_arch`.
  `RegenReport` (`edit.h:36`) does not log the swap. This is the AC01 negative case. `edit.cpp` belongs to F14.
- `src/generators/engine_limits.cpp:56` `fallbackChain` per role; `composeSong` uses it through `runWithFallback`
  and always reports the fallback (MG-636). Announced fallback is allowed; silent replacement is not.

Surfaces today:
- CLI `midigenesis` (`src/cli/main.cpp:56` option table): `generate --preset|--prompt|--strategy ROLE=ID`, `presets`,
  `aliases`, `strategies [--search --category --role --seed-policy --include-disabled --pins]`, `catalog`, `preview`.
- MCP (`src/mcp/*`): `engines.search` (`inspection_tools.cpp:539`), `generator.describe`/`generator.run`
  (`generator_tools.cpp:278,288`), `arrangement.templates`, `song.compose_draft` (`song_workspace_tools.cpp:360`, fields
  preset/seed/tempo/key/form/title/critique_rounds). No recipe tool. `src/mcp/catalog.cpp:145-175` writes catalog
  counts (tool additions change those counts and the docs table it renders).

## 3. Proposed initial interface (what other groups code against)

All of it lives in `mg_core` (no Qt, no network, no file I/O in the core functions). Namespace `mg::gen::recipe`.
New files: `include/midigenesis/generators/recipes.h`, `src/generators/recipes.cpp`.

### 3.1 Data types

```cpp
namespace mg::gen::recipe {

// Global availability of a strategy id. Default for all 292 existing ids: Active (no output change).
enum class Availability { Active, Deprecated, Retired };
// Deprecated: still runs, every surface warns and names the replacement.
// Retired: not offered for new work; a stored reference loads only through an explicit migration (never silently).

// Per use-case standing of a strategy or recipe version. Never global, never a score.
enum class Standing { Experimental, Candidate, Promoted, Demoted };

// Strongest evidence actually held for one (subject, version, use case). Ordered.
enum class EvidenceGrade { None, Technical, PairedMidi, OwnerListening };
// Technical: independent SMF/intent/role checks passed. PairedMidi: F46 paired baseline/candidate MIDI with decision.
// OwnerListening: a recorded owner blind session. No grade implies a listening claim below OwnerListening.

struct StrategyStatus {          // one row per non-default strategy; absent row = Active, no replacement
    std::string id; int version = 1;
    Availability availability = Availability::Active;
    std::string replacement;      // id[@version]; required for Deprecated and Retired
    std::string reason;           // required for Deprecated and Retired
};

struct UseCase {                  // "role specificity" (AC02)
    std::string id;               // e.g. "pop_first_song", "minimal_techno_bass"
    std::vector<TrackRole> roles;  // roles the use case is about
    std::string genreProfile;     // base profile id (findPreset), may be empty for role-only use cases
};

struct Promotion {               // written by F46 KIT-06 decisions, read by catalog surfaces
    std::string subject;          // strategy id or recipe id
    int version = 1;
    std::string useCase;
    TrackRole role;               // the role the decision covers
    Standing standing = Standing::Experimental;
    EvidenceGrade grade = EvidenceGrade::None;
    std::string evidenceRef;      // F46 decision record id; empty for None
    std::string buildRef;         // build/version the evidence was produced on (staleness check)
    std::vector<std::string> limitations;
};

struct RecipeRole {
    TrackRole role;
    std::string strategy; int strategyVersion = 1;   // pinned; mismatch with registry = recipe.version_mismatch
    std::string instrument;                           // theory::findInstrument name; empty = role default
    int low = -1, high = -1;                           // declared range; -1 = from instrument/lane (current path)
    std::map<std::string, double> params;              // only params the strategy declares
    double minEnergy = 0.0;
};

struct Recipe {
    std::string id; int version = 1;                  // id ^[a-z][a-z0-9_]{0,63}$, (id, version) unique
    std::string name, description;                     // genre terms only, no artist or work
    std::string useCase;                               // UseCase::id
    std::string genreProfile;                          // base preset for grammar, groove, humanize defaults
    double tempoMin, tempoMax, tempoDefault;           // inside composeSong's 40..200
    KeySignature defaultKey; int meterNumerator = 4, meterDenominator = 4;
    std::string sketchForm;                            // e.g. "a:8" (POP-02 first 8 bars)
    std::string songForm;                              // e.g. "intro:8,verse:16,build:8,chorus:16,break:8,return:16,outro:8"
    std::vector<RecipeRole> roles;                     // order = generation order
    bool coordinated = false;                          // reserved for F18 rhythm guide; must be false in v1 recipes
    Standing standing = Standing::Experimental;        // derived from promotions; stored copy for display only
    std::vector<std::string> limitations;              // always shown with the recipe
};

struct RecipeOverrides { std::optional<double> tempo; std::optional<KeySignature> key; std::string form;
                         bool fullSong = false; bool humanize = true; };
}
```

### 3.2 Functions

```cpp
const std::vector<Recipe>& builtinRecipes();                       // compiled-in table, sorted by id then version
Result<Recipe> findRecipe(std::string_view id, std::optional<int> version = {});  // latest when no version
                                                                    // recipe.unknown, recipe.unknown_version
Status validateRecipe(const Recipe&, const GeneratorRegistry& = GeneratorRegistry::builtin());
Result<ComposeRequest> recipeRequest(const Recipe&, const RecipeOverrides&, std::uint64_t seed);
Json recipeJson(const Recipe&);            Result<Recipe> recipeFromJson(const Json&);   // schema midigenesis.recipe/1

const std::vector<StrategyStatus>& strategyStatuses();             // empty in v1 => every id Active
Result<StrategyStatus> strategyStatus(std::string_view id, const GeneratorRegistry& = GeneratorRegistry::builtin());
// Stored reference (Track::engine, MGL ENGINE, request strategyOverride) -> runnable id. Never substitutes.
struct StoredRef { std::string id; std::optional<int> version; };
Result<std::string> resolveStoredStrategy(const StoredRef&, const GeneratorRegistry& = GeneratorRegistry::builtin());
// strategy.unknown (not registered), strategy.retired (names replacement + migration), ok + warning text for Deprecated
struct Migration { std::string from; int fromVersion; std::string to; int toVersion; std::string reason; };
Result<std::vector<std::string>> migrateStoredStrategies(Composition&, const std::vector<Migration>&);  // explicit only;
                                                                    // returns one report line per changed track

std::optional<Promotion> promotionFor(std::string_view subject, int version, std::string_view useCase, TrackRole);
Status checkPromotion(const Promotion& proposed, std::string_view currentBuildRef);   // AC04 rules below
}
```

Validation errors (`validateRecipe`), all product-facing diagnostic codes:
`recipe.bad_id`, `recipe.unknown_strategy`, `recipe.version_mismatch` (pinned version differs from registry),
`recipe.role_mismatch` (strategy's `StrategyInfo::roles` lacks the role: the "invalid pairing" of AC03),
`recipe.unknown_param`, `recipe.param_range`, `recipe.bad_range` (low >= high, outside 0..127, or outside instrument),
`recipe.bad_tempo` (outside 40..200 or default outside min..max), `recipe.bad_form`, `recipe.unknown_profile`,
`recipe.retired_strategy`, `recipe.duplicate_role`, `recipe.coordinated_unsupported` (until F18 lands).

`checkPromotion` rules (AC04): grade None or Technical may give at most `Candidate`; `Promoted` needs PairedMidi or
higher and a non-empty `evidenceRef`; `buildRef` or recipe/strategy version different from current => `promotion.stale`;
text for any grade below OwnerListening must not say "listened" or "preferred" (surface strings are fixed per grade).
A demotion needs no new evidence (AC06 "weak evidence demotes").

### 3.3 How a recipe runs (no new generation path)

`recipeRequest` maps a recipe onto the existing `ComposeRequest`: `preset = genreProfile`, `roles` = recipe roles,
`strategyOverride` = each role's strategy, `roleParams` = params, `tempo`/`key`/meter from recipe or overrides,
`form` = sketchForm or songForm. `composeSong` is unchanged, so a recipe that only restates the `pop` profile gives the
same notes as `generate --preset pop` with the same request and seed. That is the parity test.

Two gaps in `ComposeRequest` that a recipe cannot express today: per-role instrument and per-role range. v1 keeps
`low/high/instrument` at -1/empty (current path) and validates any declared value only. Adding an optional
`roleInstrument`/`roleRange` to `ComposeRequest` is a separate opt-in change (absent = byte-identical) in the richer
slice. Open question Q3.

Provenance: when a recipe is used, the caller sets `Composition::metadata["recipe"] = "<id>@<version>"` and the
reproducibility manifest gains `"recipe": {"id","version"}` only when present (no change for other songs).

### 3.4 Surfaces (names other groups can rely on)

CLI `midigenesis` (src/cli/main.cpp option table):
- `midigenesis recipes [ID[@V]] [--json]` list or show; last line is the total, like `presets`.
- `midigenesis recipes validate FILE.json` validates a recipe document (no generation).
- `midigenesis generate --recipe ID[@V] [--full-song]` mutually exclusive with `--preset` and `--prompt`
  (proposed code `cli.conflicting_options`, exit 2). Without `--full-song` the sketch form is used.
- `midigenesis strategies --status` adds an availability/standing column; default output unchanged.

Studio CLI: `studio recipes list|show|validate --json` with the same JSON as MCP (one shared serializer, recipeJson).

MCP (read-only, SideEffect none, not added to any role's curated tool subset by default):
- `recipes.list` {use_case?, role?} -> items {id, version, use_case, standing, grade, roles, limitations}.
- `recipes.describe` {id, version?} -> full recipeJson plus validation result.
- `song.compose_draft` gains optional `recipe` ("id" or "id@N"), exclusive with `preset` (proposed code `tool.conflicting_fields`).

Tool and command additions change `src/mcp/catalog.cpp` counts and the CLI reference; update those goldens in the
same feature.

### 3.5 Lifecycle states in one table

| State | Who sets it | Runs? | Offered for new work? | Stored reference on load |
|---|---|---|---|---|
| Active / Experimental (default) | nobody, default | yes | yes, under "all strategies" | loads unchanged |
| Active / Candidate | F46 decision, grade >= Technical | yes | yes, marked candidate | unchanged |
| Active / Promoted (per use case) | F46 decision, grade >= PairedMidi, not stale | yes | yes, shown first for that use case only | unchanged |
| Active / Demoted (per use case) | F46 decision or staleness | yes | yes, not shown first | unchanged |
| Deprecated | owner-approved status row with replacement | yes, warns | hidden from first-song lists, still searchable | loads, warning names replacement |
| Retired | owner-approved row after AC05 caller and regression map | no | no | refused `strategy.retired` until explicit `migrateStoredStrategies` |

Removing a registry entry is never part of F19. Retirement keeps the id registered (so `contains` is true) and blocks
new runs through status, which keeps AC01 "same compatible ID or explicit migration".

## 4. Initial recipe content (v1)

One recipe only, `pop_first_song@1`, use case `pop_first_song`, base profile `pop`, C major, 112 (96-124), 4/4,
sketch form 8 bars, song form the POP-04 80-bar form. Roles in order: Drums `drums_rock`, Bass `bass_root_fifth`,
Piano `comp_broken`, Lead `motif_repetition` (the current pop profile minus the pad). Standing Experimental,
grade None, limitations: "technical checks only; not listening-validated; harmony from the pop grammar, not a fixed
I-V-vi-IV". Final strategy choice waits for the F06 baseline audit of the current pop output; the recipe must not
claim a better result than the current profile before F46 evidence exists.

## 5. File ownership (F19 initial)

Owns (new): `include/midigenesis/generators/recipes.h`, `src/generators/recipes.cpp`, `src/cli/recipes_cli.cpp`
(or a block in main.cpp if F09 has not split it), `src/mcp/recipe_tools.cpp`, `tests/core_standalone/recipes_check.cpp`,
`tests/cli/recipes_*.cmake`, recipe fixtures under the F07 canonical test-data location.
Touches (small, coordinated): `src/cli/main.cpp` option table and dispatch (also touched by F09/F27 - one writer per
path, ask PM for order), `src/mcp/song_workspace_tools.cpp` (compose_draft field), `src/mcp/catalog.cpp` counts,
`src/export/package.cpp` (recipe field in manifest; F11/F22 also own this file), CMake source lists.
Does not touch: `song.cpp`, `genre_profiles.cpp`, `math.h`, `math_engines.cpp`, `edit.cpp` (F14), `bass_interaction.cpp`
(F18). The edit.cpp:144 hidden replacement fix is requested from F14 using `resolveStoredStrategy`.

## 6. Predecessors

Hard: F06 baseline (current pop default output and timing), F07 (canonical resource and fixture location),
F08 (shared Result/error helpers if changed), F09 (CLI layout), F10 (bounded JSON parser for `recipes validate`).
Soft: F46 KIT-01..03 for Promotion writes (KIT-06 consumes this interface), F13 for the intent/role check used in the
AC03 evidence, F14 for the edit.cpp fix. Richer recipes: F17 (arrangement), F18 (coordinated flag).

## 7. Independent oracle and tests

- AC01: hand fixture project (.mgproj JSON written by hand) with `engine` = an existing experimental id, one with a
  retired id (test-only registry with a status row), one with an unknown id. Expect: unchanged load; `strategy.retired`
  naming the replacement; `strategy.unknown`. Planted negative: regen on a track with an unknown engine must fail or
  report, never swap (needs F14).
- AC02: test-only promotion table; `promotionFor(id, v, "minimal_techno_bass", Bass)` is Promoted, the same id for
  `pop_first_song` Lead is absent. No API returns a cross-use-case score.
- AC03: hand-written invalid recipes, one per error code (bass strategy on Lead role, version 2 pin of a version 1 id,
  range 90..60, tempo 250, unknown param). Valid recipe: generate with seed 1, independent SMF reader (F11) checks
  track count, roles, channel 10 drums, bar count of sketch and song form, tempo and meter at tick 0.
- Parity: `pop_first_song@1` request vs `generate --preset pop --strategy` equivalent request, same seed: identical
  canonical note digest. All 292 catalog fingerprints unchanged (existing catalog goldens).
- AC04: `checkPromotion` table test: Technical -> Promoted refused; stale buildRef refused; surface text per grade fixed.
- Expected values written by hand by a reviewer other than the implementer (plan §2.3).

## 8. Risks

- Recipe becomes a second preset system. Mitigation: recipe = pinned subset over `GenrePreset` + `ComposeRequest`,
  no new generation code; base profile still supplies grammar, groove and humanize.
- Count-driven retirement. Mitigation: no API deletes; retirement only through a status row with reason, replacement
  and a reviewed caller map (AC05).
- Golden churn in CLI reference/MCP catalog counts. Mitigation: update in the same feature, named in tasks.
- Promotion data drifting from evidence. Mitigation: evidenceRef + buildRef + version staleness check.

## 9. Open questions (recommended default in bold)

- Q1 Where recipe and status data live: **compiled-in C++ table in mg_core for v1** (like genre_profiles.cpp, no I/O,
  Qt-free), with `recipeJson` so F46 and F07 can later load a canonical resource file. Alternative: JSON resource now.
- Q2 Where Promotion records live: **F46 writes decision records; a reviewed compiled-in promotions table is updated by
  a normal commit** (no runtime write into the product). Alternative: product reads F46 output at runtime (rejected:
  couples product to research output folders).
- Q3 Per-role range/instrument in ComposeRequest: **defer to the richer slice**, validate only in v1.
- Q4 Stored strategy version: projects store only the id today. **Do not add a version field to .mgproj in v1**; the
  manifest already stores catalog sha256. Add `engineVersion` to Track only if a version-2 change with migration appears.
- Q5 Should edit.cpp:144 refuse or report? **Report the substitution in RegenReport and the UI (announced, like MG-636)
  when the caller gave no strategy; refuse when the stored id is Retired.** Owned by F14; needs a behavior spec.
- Q6 Pad role in the pop recipe: **leave it out of v1** (plan starts with four roles; optional pad only if it adds value).
