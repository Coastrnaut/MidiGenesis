# MG-634 evidence: prompt aliases and analysis profiles

Branch feat/mg-634-aliases (warm slot 5), based on feat/mg-635-genre-presets (not yet merged into main). Source
revision at evidence capture: fab660b69e2e022f3b3c08c627ec4024f3632492 plus the uncommitted implementation recorded in the following commit.
Predecessor divergence: MG-633 (batch campaigns) is not started; this feature does not depend on it.

## Acceptance (actual output, Release build)

acceptance-resolve.log (`midigenesis aliases --resolve ...`):

| Prompt | Preset | Announcement |
|---|---|---|
| lofi | lofi_hiphop | lofi_hiphop (matched "lofi") |
| boom bap | boom_bap | boom_bap (matched "boom bap") |
| pop | pop | pop (matched "pop") |
| a song about the sea | progressive_trance (fallback) | no genre word in the prompt matched a preset; using the default preset progressive_trance (see: midigenesis aliases) |

`generate --prompt "lofi hip hop"` prints `prompt preset: lofi_hiphop (matched "lofi hip hop")` before the
`wrote` line (cli.prompt_preset_lofi); a prompt with no genre word prints `notice: ...` (cli.prompt_preset_fallback).

Weights: preset_aliases_check.log - 57 presets, 15 authored (unchanged), 36 derived, 6 neutral; 138 alias phrases;
a 4000-character prompt resolves in about 0.1-0.2 ms.

## Logs

- red-phase.log: new tests before the implementation (stubs): 14 of 16 failed as expected (cli.aliases_rejects_arguments
  and cli.analyze_profile_setup passed trivially).
- build-release*.log, green-targeted.log: Release build and the 17 new tests, all pass.
- release-full.log: full Release suite after the first implementation, 1098/1102. Failures and resolution:
  - benchmark.comparative_report: prompt P030 ("Lo-fi study loop") now resolved to lofi_hiphop, changing 4 frozen Round 2
    cells. Fixed by keeping the Round 2 genre reading local to the frozen benchmark (no report change).
  - test_composer_journey: the lead composer refused "pop" (it knew only the 10 historical presets). Fixed: its genre
    lookup covers every catalogued profile.
  - ux.capability_map, ux.capability_map_negative: orphan MG-624 refused-plan controls; pre-existing on this base (main
    fixed it in b9458453, which this branch does not contain yet); not touched by MG-634.
- fix-rerun.log: benchmark, composer, orchestration, full song, CLI and the new check after the fixes: 182/182 pass.
- core-build.log, core-tests.log: Qt-free core (windows-msvc-core-release) build and 180/180 targeted core tests pass.
- docs-governance.log: governance/docs/ux/design checks.
- research_check.py and round5_research_check.py: OK.

## Fixtures and hashes

No committed fixture, MCP interop fixture or report changed. The Round 2 comparative report is preserved by design.

## Limitations

- No fuzzy matching or other languages; a requested genre with no preset cannot be named in the notice (it says no
  genre word matched).
- Derived and neutral weights are uncalibrated guards (labelled by basis), not quality judgements.
- Intended output changes: prompts saying "rock", "waltz", "hip hop", "blues", "house" and the other new aliases now
  follow their preset instead of the default.
- No provider, listening or human evaluation was run (none needed). Privacy: the resolver logs and stores nothing.

## Convergence (speckit-converge, Phase 7)

- T016 (FR-005/FR-004 partial): the composition wizard's genre list held only the 10 historical presets, so a prompt
  resolving to a newer preset kept the previous genre without a word. The list now holds all 57 catalogued profiles
  and a label states the prompt's genre or announces that no genre word matched (test_studio wizardValidation).
- T017: the analysis branch "recorded preset without a weight profile" is unreachable now that all 57 presets have
  profiles; it stays as a defensive branch with its own profileNote text.
- converge-rerun.log: 73/75 pass; the 2 failures are the pre-existing ux.capability_map orphans named above
  (7 MG-624 controls, fixed on main by b9458453), unchanged by MG-634 (the new wizard label has no objectName).
