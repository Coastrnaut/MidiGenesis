# Tasks: MG-634 Prompt aliases and analysis profiles

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli-and-core.md, quickstart.md
**Tests**: required (constitution V, test-first); red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create evidence folder `.autonomy/evidence/MG-634/` and record the base revision (`git rev-parse HEAD`) in `.autonomy/evidence/MG-634/README.md`

## Phase 2: Foundational (tests first)

- [X] T002 Write the Qt-free check `tests/core_standalone/preset_aliases_check.cpp` covering: acceptance words (lofi -> lofi_hiphop, boom bap -> boom_bap, pop -> pop, pairwise different; FR-001, SC-001), fallback announcement for "a song about the sea", "", "   ", "!!!", "reggaeton anthem" (FR-004, SC-002), normalisation ("Lo-Fi", "LOFI", "lofi   hip-hop", "R&B", "drum & bass"; FR-002), whole words ("popular", "rockets", "trapped", "popcorn" fall back; FR-002), tie-break and also-matched ("jazz and rock fusion" -> jazz, alsoMatched [rock]; "progressive rock" -> progressive_rock; "deep house" -> deep_house; FR-003), table invariants (phrases non-empty, unique, normalised, sorted, every preset catalogued; data-model PresetAlias rules), reachability of all 57 presets by id and by name (SC-004), weight profiles for all 57 presets ("non-negative, sum 1, catalogued metric ids", basis in {authored, derived:<authored>, neutral}; FR-007, FR-008, SC-003), authored profiles unchanged (15 names, basis authored), weightProfileFor unknown -> `score.unknown_profile`, compilePrompt integration (genre unset on fallback, presetResolution carried), determinism (resolve twice equal; NFR-001), 4000-char prompt timing bound (NFR-002)
- [X] T003 Register `core.preset_aliases` in `tests/CMakeLists.txt` (mg_core_tests program, core-only too) and CLI tests: `cli.aliases` (count line), `cli.aliases_resolve_lofi|boom_bap|pop|fallback|mixed`, `cli.aliases_rejects_arguments`, `cli.prompt_preset_lofi`, `cli.prompt_preset_fallback`, `cli.prompt_preset_override`, `cli.analyze_profile_project`, `cli.analyze_profile_explicit_derived`, `cli.analyze_profile_unknown`, `cli.analyze_profile_default`
- [X] T004 Add empty declarations (header only) so the check compiles, build, run the new tests and save the failing output as `.autonomy/evidence/MG-634/red-phase.log`

## Phase 3: User Story 1 + 2 + 3 - prompt words select presets; announced fallback; mixed words (P1/P1/P2)

**Independent test**: `ctest -R "core.preset_aliases|cli.aliases|cli.prompt_preset"`

- [X] T005 [US1] Implement `include/midigenesis/generators/preset_alias.h` and `src/generators/preset_alias.cpp` (normalizePromptWords, presetAliases built from ids, names and curated synonyms, resolvePromptPreset per research R2-R5); re-run `cmake --preset windows-msvc` and `windows-msvc-core` (new file in a glob)
- [X] T006 [US1] Replace the genre list in `ai::compilePrompt` (`src/ai/ai.cpp`) with the resolver; add `ConstraintSet::presetResolution` and `FallbackReport::presetNote` in `include/midigenesis/ai/ai.h`; set presetNote in `planWithFallback` when the algorithmic planner runs
- [X] T007 [US2] Command line: print the resolution line or `notice:` line in `generate --prompt`, the override line with `--preset` (`src/cli/main.cpp`)
- [X] T008 [US2] Studio simple flow: optional `gen::PresetResolution*` out-param in `include/midigenesis/shell/simple.h` / `src/shell/simple.cpp`; style chosen explicitly -> preset = style, no fallback announcement; show the announcement in `src/gui/simple_compose_page.cpp` only if an existing status text exists (else record follow-up)

## Phase 4: User Story 4 - analysis weights for every preset (P1)

**Independent test**: `ctest -R "core.preset_aliases|cli.analyze_profile|test_analysis|core.genre_presets"`

- [X] T009 [US4] Add `WeightProfile::basis` (default "authored") and `presetWeightProfiles()` in `include/midigenesis/analysis/analysis.h`; implement derivation (override, family, neutral) in `src/analysis/analysis.cpp`; `weightProfileFor` falls through to the preset table
- [X] T010 [US4] `midigenesis analyze`: `source`, `basis`, `profileNote` for default, `compositeError` for unknown explicit names (`src/cli/main.cpp`)

## Phase 5: User Story 5 - documented alias table (P3)

- [X] T011 [US5] `midigenesis aliases [--resolve TEXT]` in `src/cli/main.cpp` plus usage line
- [X] T012 [P] [US5] Generate `docs/guides/prompt-aliases.md` from the actual `midigenesis aliases` output and write `docs/round5/research/prompt-aliases.md` (evidence EP-13/F1/F2/paper X2 with limits, curated synonym rationale, weight derivation table for all 57 presets from actual output)

## Phase 6: Polish and verification

- [X] T013 Build Release and core-release (`-j 16`), run targeted tests and the regressions `analysis|genre|preset|cli\.|mcp\.|benchmark|lead|simple|shell|docs\.|governance\.`; save logs in `.autonomy/evidence/MG-634/`
- [X] T014 Regenerate any fixture whose output changed (MCP interop fixtures, catalog docs, benchmark reports) from actual output; explain every change in the evidence README
- [X] T015 Update evidence README (acceptance demonstration, counts, limitations, divergence note) and commit scoped

## Dependencies

T001 -> T002 -> T003 -> T004 -> (T005 -> T006 -> T007, T008) and (T009 -> T010) -> T011 -> T012 -> T013 -> T014 -> T015.
US1-3 and US4 are independent after T004.

## Parallel examples

T012 documentation can be written while T013 builds run. T009 (analysis) and T005 (generators) touch disjoint files.

## Optional real validation (not required, not run)

- Rerun the research X2 prose set (`exp/briefs.json` on research/paper) through `aliases --resolve` to count matches;
  this is research-owned measurement, left to the research lead.
- No provider (Claude/Qwen) run is needed; provider planning is unchanged.

## MVP

US1 + US2 (resolver, compilePrompt, CLI line).

## Phase 7: Convergence

- [X] T016 List every catalogued genre profile in the composition wizard genre combo (`src/gui/panels.cpp`) and add the prompt resolution announcement (matched preset or announced fallback) to the wizard's notice list so a resolved newer preset is selected and a fallback is never silent, with a GUI test, per FR-005/FR-004 (partial)
- [X] T017 Record in the evidence README that the "recorded preset without a profile" analysis path is unreachable now that all 57 presets have profiles (kept as a defensive branch) per Spec Invariants (partial)
