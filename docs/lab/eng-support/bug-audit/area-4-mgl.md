# RP-178 area 4: MGL song language (parse, compile, lint, diagnostics, guide)
Tree: research/paper 78e708ea (main 7ab065e2) | Programs: Release build of 2026-12-04 11:19 (reports source 46d75dd-dirty; main was 04c1082c) | Date: 2026-12-04 | Auditor: area 4

Inputs and outputs of every run are under `out/rp178/area4/` (gitignored): `ex/` (14 guide examples copied verbatim
from docs/mgl/grammar.md, docs/mgl/model-reference.md and docs/samples/morning_canon.mgl), `err/` (53 typical-mistake
and limit plans), `mcp.py` / `mcpcmp.py` / `mcpsess.py` (python -I stdio JSON-RPC drivers with a 110-120 s timeout),
`mcpcmp.txt` / `mcpcmp2.txt` / `validate_errs.txt` (raw results). Commands below assume
`B=out/rp178/bin`, the Qt PATH prefix, the scratch profile and `cd out/rp178/area4`.

## Flows walked
| id | flow | walked (yes/code-only/not exercisable) | coverage (covered/partial/none) | tests / proposed test |
|---|---|---|---|---|
| W4-01 | Every guide example (grammar.md x5, model-reference.md x8, morning_canon.mgl) through `midigenesis mgl validate` | yes (14/14 ok) | covered | `docs.mgl_grammar_complete`, docs checker for model-reference |
| W4-02 | Same examples through `mgl compile --seed 7` | yes (14/14 exit 0) | partial | proposed: compile every model-reference example and assert pickup/notes placement (F4-04) |
| W4-03 | Same examples through `mgl validate --lint` and `--lint --json` | yes (10/14 warn) | partial | `mgl_lint_check`; proposed: guide examples lint-clean (F4-15) |
| W4-04 | `mgl format` -> re-parse -> `format --check` -> second format byte-equal -> compiled MIDI byte-equal | yes (14/14 idempotent, MIDI identical) | partial | mgl_check format cases |
| W4-05 | Canonical JSON form round trip (`format --json`, back to text, compile JSON) | yes (14/14 identical) | partial | schema/format fixtures |
| W4-06 | Typical mistakes: missing bar count, missing BARS word, empty bar, bad/unknown chord, unknown instrument/engine/role, bad durations (1/3, 0.25, 1/0, count mismatch), duplicate section/track/theme, undefined theme/FROM/phrase item/harmony/section, LOCK out of range, unknown PATCH track, PATCH past the end, CHANNEL 17/PROGRAM 128, TEMPO 0/100000, 0 bars, REGISTER C-2, METER 6/8., unknown PARAM, lowercase header/keyword, MGL 2 | yes (CLI) | covered for parse/semantic codes; none for patch-at-validate (F4-02) and patch past end (F4-03) | tests/fixtures/mgl/parse/errors.json, semantic/cases.json, patch/cases.json (apply stage only) |
| W4-07 | Encodings: BOM, CRLF, CR-only, tab indent (columns checked on errors), UTF-16, binary junk, unicode sharp/flat in KEY and chords, unicode in title and comment | yes | partial | proposed: unicode accidental hint test (F4-11) |
| W4-08 | Limits: empty file, whitespace only, header only, 2.6 MB file, 2000 sections + 16 tracks, harmony groups nested 8 and 40 deep, repeats 1000^3, 65-char name, 100000-bar section | yes (no crash, no hang; all < 2 s) | partial | `mgl fuzz` (300 iterations, seed 178: exit 0) |
| W4-09 | MCP `midigenesis_mcp`: initialize, tools/list (76 tools), mgl.validate / mgl.lint / mgl.format on all 67 plans, diagnostics compared with the CLI | yes | partial | tests/core_standalone/mcp_check.cpp; proposed: CLI/MCP parity test (F4-01) |
| W4-10 | MCP `mgl.compile_candidate` in a session (`--grant candidate.write`, session-only project) | yes | partial | mcp_check |
| W4-11 | `midigenesis_ws_mcp --workspace` tools/list and mgl.validate | yes (same behaviour as midigenesis_mcp) | partial | same as W4-09 |
| W4-12 | `midigenesis_ws import --format mgl` (ok, errors, BOM, CRLF, empty, header-only, 2.6 MB, binary) | yes | partial | proposed: import diagnostics carry line:column (F4-07) |
| W4-13 | `mgl decompile` of compiled examples, pickup plan and patch-past-end plan | yes | partial | MG-665 decompile tests |
| W4-14 | `mgl format PLAN --out PLAN` / `--out existing`, stdout vs `--out` line endings, usage text | yes | none | proposed: format same-path refusal (F4-05) |
| W4-15 | Studio MGL editor (diagnostic list, underline, hint display, format button) | code-only (src/gui/mgl_editor.cpp) | partial | mg_qt_tests MGL editor cases; see L4-01 |

## Findings

### F4-01 [major] MCP mgl.validate says ok:true for plans the compiler then refuses
- Impact: Claude Code / any MCP client (and the in-app tool loop) validates a plan, is told `ok: true`, then `mgl.compile_candidate` refuses it; the CLI `mgl validate` on the same text exits 5. A model following the guide's validate-then-compile loop wastes a turn and gets a contradictory answer from the same product.
- Reproduction (run): `python -I mcpcmp.py $B/midigenesis_mcp.exe $B/midigenesis.exe err/huge_sections.mgl` (16 tracks without CHANNEL) → observed: MCP `{"ok": true, "diagnostics":[{"code":"mgl.arr.too_many_tracks","severity":"warning"...}]}`; CLI `2020:1: error mgl.arr.too_many_tracks ... exit 5`; then `python -I mcpsess.py ... err/huge_sections.mgl` → `mcp.compile.invalid: mgl.arr.too_many_tracks at line 2020 ... (nothing was stored)`. The same split shows on the guide's own examples: grammar.md HARMONY example and model-reference `pickup_melody` get `mgl.compile.no_effect` / `mgl.compile.theme_loop` warnings from the CLI and none from MCP. `midigenesis_ws_mcp --workspace` behaves the same.
- Expected: one validation for every entry point; MCP `mgl.validate` returns the same diagnostics (codes, severities, ok) as `midigenesis mgl validate` and the studio editor check.
- Actual: CLI validate runs `mgl::previewCompile` (arrangement, channel budget, compile warnings); MCP runs only `parseAny` + `validateSemantics`.
- Location: src/mcp/mgl_tools.cpp:68 (runValidate) vs src/cli/mgl_cli.cpp:213 (cmdValidate uses previewCompile); studio uses mgl::checkPlan src/mgl/editor.cpp:330
- Fix: make runValidate call the same core entry as the CLI (`previewCompile` or `checkPlan` without a lock base) and return its diagnostics; keep the description in sync ("names, references, engines, keys, chords, ranges, arrangement and compile checks").
- Acceptance test: new core/MCP parity test feeding every plan in tests/fixtures/mgl plus err/huge_sections-style input to both `mgl validate` (CLI) and MCP `mgl.validate`; passes when the (line, column, severity, code) sets and ok/exit agree; fails now on too_many_tracks (ok true vs exit 5).
- Dedup: new

### F4-02 [major] Every validate path accepts PATCH on a track that does not exist; only compile refuses it
- Impact: a user or model writes `PATCH TRACK GHOST ...` (typo or renamed track), sees `ok ... warnings=0` in the CLI, `ok: true` over MCP and a valid plan in the studio check, then compile / import / compile_candidate fails.
- Reproduction (run): `midigenesis mgl validate err/patch_unknown_track.mgl` → observed: `ok err/patch_unknown_track.mgl warnings=0 notes=0` (exit 0); `midigenesis mgl compile err/patch_unknown_track.mgl --out x.mid` → `6:1: error mgl.patch.unknown_track: the composition has no track 'GHOST'` (exit 5); `midigenesis_ws import ... --format mgl` → `ws.import.plan ... mgl.patch.unknown_track` (exit 5); MCP mgl.validate `{"diagnostics": [], "ok": true}`.
- Expected: validate reports `mgl.sem.unknown_reference` (or `mgl.patch.unknown_track`) at the PATCH line with the hint naming existing tracks.
- Actual: the check exists only in the patch apply stage after generation.
- Location: src/mgl/patch.cpp:109 (only check); src/mgl/semantic.cpp (no PATCH track reference check)
- Fix: add a semantic check in validateSemantics: every `PATCH TRACK name` must name a declared TRACK (error, path `/patches/i/track`, hint "declare TRACK name or patch one of: A, B, ..."). Keep the apply-stage check for projects patched against a base.
- Acceptance test: tests/fixtures/mgl/semantic/cases.json case `patch_unknown_track` expecting the error at validate stage; passes when `mgl validate` exits 5 and MCP returns ok:false; fails now (exit 0).
- Dedup: new

### F4-03 [major] PATCH after the last section silently extends the song past its reported length
- Impact: a PATCH region outside the plan (`BARS 9..12` in a 4-bar plan) passes validate, compile prints `bars=4`, but the MIDI file contains a note at bar 9 after four bars of silence. The user exports a song with a dead gap and a stray note and is told it is 4 bars long.
- Reproduction (run): `midigenesis mgl compile err/patch_past_end.mgl --seed 1 --out cmp/patch_past_end.mid` → observed: `wrote ... tracks=1 notes=33 bars=4 seed=1` (exit 0); `midigenesis mgl decompile cmp/patch_past_end.mid` → `SECTION ALL 9 BARS ... NOTE C4 AT BAR 9 LENGTH 1/4`. MCP compile_candidate also stores it (`"notes": 33, "warnings": 0`).
- Expected: an error (or at least a warning) `mgl.patch.beyond_end`: "patch region 9..12 lies after the plan end (bar 4)"; the compile summary's bar count matches the written file.
- Actual: no diagnostic; summary bar count disagrees with the file.
- Location: src/mgl/patch.cpp:112-113 (region start/end taken from the timeline without a check against the last section bar)
- Fix: in validateSemantics (or the patch stage) refuse PATCH ranges whose `from` or `to` exceed the total section bars (pickup bar 0 allowed), with the hint "extend the sections or patch bars 1..N".
- Acceptance test: patch/cases.json case `beyond_end` (4-bar plan, `PATCH ... BARS 9..12`) expecting `mgl.patch.beyond_end`; passes when validate exits 5; fails now (exit 0, notes=33).
- Dedup: new

### F4-04 [major] PICKUP leaves the pickup bar silent; the "pickup_melody" reference example plays its pickup note on the downbeat
- Impact: model-reference.md is the language description sent to Claude and Qwen. Its `pickup_melody` example ("A quarter-note pickup ... on a theme track") compiles to an empty first beat followed by the whole melody shifted a quarter late against the plan's intent, so every AI or hand-written plan that copies the pattern starts with a silent beat and puts the anacrusis on beat 1. No diagnostic says the pickup is empty.
- Reproduction (run): `midigenesis mgl compile ex/model-reference_8.mgl --seed 7 --out cmp/model-reference_8.mid` → `bars=5`; `midigenesis mgl decompile cmp/model-reference_8.mid` → observed: `METER 1/4` / `METER 4/4 AT BAR 2` / `NOTE F4 AT BAR 2 LENGTH 1/4 ...` (bar 1 = the pickup is empty; F4, meant as the pickup, sits on the first downbeat). The lint then reports the consequences as theme faults: `lint.theme.bar_sum` (9/4 not whole bars), `lint.theme.barline_crossing` (note 5), `lint.theme.strong_beat_chord` (note 3 C5 over Eb at bar 2 beat 1). Notes can only be placed in the pickup with `PATCH ... BAR 0` (err/pickup_patch.mgl compiles with 1 note), which no guide shows.
- Expected: either a THEME on a track playing the first section starts in the pickup (its first notes fill bar 0), or the compiler warns `mgl.compile.pickup_empty` ("the pickup bar has no notes; write them with PATCH TRACK t BAR 0") and the reference example is changed to a form that really plays a pickup.
- Actual: sections start at bar 1 (coverage-matrix.md: "sections still start at bar 1"), the pickup stays silent, the example's description is false.
- Location: src/mgl/examples.cpp:91-100 (pickup_melody example and description); theme tiling from section start in src/mgl/arrangement.cpp / compiler (pickup only passed to the timeline, src/mgl/timeline.cpp:193-211); lint ignores the pickup offset src/mgl/lint.cpp:372-405
- Fix: short term, add a compile warning when PICKUP is set and bar 0 has no notes, and rewrite the example to `PATCH TRACK MELODY BAR 0 { NOTE F4 AT BAR 0 BEAT 4 LENGTH 1/4 }` with a theme that starts on the downbeat (regenerate model-reference.md). Longer term (new MG id), let the first section's THEME start at -PICKUP.
- Acceptance test: compile test on the pickup_melody example asserting a note-on inside the pickup ticks (0 <= tick < pickup length) and no `lint.theme.bar_sum` warning; passes when fixed; fails now (first note at the bar 1 downbeat).
- Dedup: new

### F4-05 [major] `mgl format PLAN --out PLAN` overwrites the source and deletes every comment, exit 0
- Impact: a user who formats in place (the natural use, and what the `--check` message suggests with `--out FILE`) loses all their comments for good; `--out` also replaces any other existing file without asking. The only signal is a note printed after the overwrite.
- Reproduction (run): `cp ex/grammar_1.mgl fmt/inplace.mgl; midigenesis mgl format fmt/inplace.mgl --out fmt/inplace.mgl` → observed: `note mgl.fmt.comments_dropped: 2 comments were dropped ...`, exit 0, `grep -c "//\|/\*" fmt/inplace.mgl` = 0. `--out fmt/target.mgl` over an existing file: replaced, exit 0.
- Expected: same-path output refused like `mgl registers` (`registers.same_path`, docs/mgl/README.md), or at least refused when comments would be dropped; an existing `--out` file is not replaced without `--overwrite` (the rule midigenesis_ws exports already follow).
- Actual: silent overwrite and comment loss.
- Location: src/cli/mgl_cli.cpp:258 (`if (a.has("out")) return writeText(a.get("out"), *f.text);`)
- Fix: refuse `--out` equal to the input (canonical path compare) with `mgl.fmt.same_path`; refuse an existing `--out` without `--overwrite`; when comments would be dropped and output replaces a file, refuse unless `--drop-comments` is given.
- Acceptance test: tests/cli case `mgl_format_same_path`: format a commented plan with `--out` = input; passes when exit is non-zero and the file is byte-identical afterwards; fails now (exit 0, comments gone).
- Dedup: new

### F4-06 [minor] MCP diagnostics drop the fix hint the CLI and studio show
- Impact: over MCP, `engine 'bass_octavez' is not a registered strategy` arrives without "did you mean bass_octave?"; every mgl.validate / mgl.format diagnostic lacks its hint, so the model must guess the fix the CLI states.
- Reproduction (run): MCP `tools/call mgl.validate` with err/unknown_engine.mgl → observed: `{"code":"mgl.sem.unknown_engine","column":1,"line":5,"message":"engine 'bass_octavez' is not a registered strategy","path":"/tracks/0/engine","severity":"error"}`; CLI: `... (hint: did you mean bass_octave?)`.
- Expected: a `hint` field in each MCP diagnostic (mgl.lint already has one).
- Actual: validateOutputSchema / diagnosticsJson omit hint.
- Location: src/mcp/mgl_tools.cpp:68-81 (runValidate) and the validate/format output schemas (diagnostic object without `hint`)
- Fix: add optional `hint` (string) to the diagnostic schema and serialise `d.hint`; additive, schema version bump noted.
- Acceptance test: mcp_check asserts mgl.validate on an unknown engine returns `hint` containing "bass_octave"; fails now.
- Dedup: new (MG-750 adds structured fixes, not the existing hint)

### F4-07 [minor] `midigenesis_ws import --format mgl` errors have no line:column and no hint, and stop at 5 without saying so
- Impact: an import of a plan with a typo says only `the plan has errors and was not imported: mgl.parse.bad_chord: invalid chord symbol 'Hm'`; the user has to rerun the legacy CLI to find where. Binary junk produces one very long line of five concatenated errors.
- Reproduction (run): `midigenesis_ws import err/bad_chord.mgl --into ws/bad_chord --format mgl` → observed: `error: ws.import.plan: the plan has errors and was not imported: mgl.parse.bad_chord: invalid chord symbol 'Hm'` (exit 5); legacy CLI gives `4:35: error mgl.parse.bad_chord ... (hint: use a root A-G ...)`.
- Expected: `file:line:col: error code: message (hint: ...)` per diagnostic, one per line, "and N more" when capped.
- Actual: code + message only, `; `-joined, capped at 5 silently.
- Location: src/workspace/legacy_import.cpp:179-187 (planError)
- Fix: format each diagnostic with `mgl::formatDiagnostic` (includes location and hint) and append "(N more)" when more than 5.
- Acceptance test: ws CLI test importing a plan with a bad chord at 4:35; passes when stderr contains `4:35`; fails now.
- Dedup: new

### F4-08 [minor] MCP mgl.lint returns ok:true for plans that fail validation
- Impact: song-and-album.md says "Over MCP the same lint is `mgl.lint`" (same as `mgl validate --lint`, which exits 5), but for an unknown engine, undefined theme, TEMPO 0, an out-of-range LOCK or an unknown instrument mgl.lint answers `ok: true, errors: 0` (only `rulesSkipped` hints at a problem). A model that lints only is told the plan is fine.
- Reproduction (run): `python -I mcpcmp.py ... err/unknown_engine.mgl err/undef_theme.mgl err/tempo0.mgl` → observed: `lint ok True parseOk True errors 0` for each while CLI `mgl validate --lint` exits 5.
- Expected: mgl.lint includes the validation result (`validationOk`, `validation` as the CLI `--lint --json` does) and `ok` is false when validation fails, or the guide states that mgl.lint does not validate.
- Actual: lint-only result; `ok` description "true when the plan parsed and lint found no errors".
- Location: src/mcp/mgl_tools.cpp:84-120 (lint output, runLint); docs/guides/song-and-album.md:97
- Fix: add `validationOk` and `validation` to the mgl.lint output (same core call as F4-01) and define `ok = parseOk && validationOk && lint errors == 0`.
- Acceptance test: mcp_check: mgl.lint on an unknown-engine plan returns ok:false and a validation diagnostic `mgl.sem.unknown_engine`; fails now.
- Dedup: new

### F4-09 [minor] Semantic and arrangement errors always point to column 1 of the statement, not the offending word
- Impact: in a long one-line TRACK or HARMONY, `5:1: error mgl.sem.unknown_engine` or `4:1: error mgl.sem.unknown_chord: chord 'Fmj7'` underline the start of the line in the studio and give no column in the CLI; parse errors on the same line give exact columns (4:35), so users see two levels of precision.
- Reproduction (run): `midigenesis mgl validate err/bad_chord2.mgl` → observed: `4:1: error mgl.sem.unknown_chord: chord 'Fmj7' ...` (the chord is at column 20); err/unknown_instrument.mgl `5:1`; err/repeat_huge.mgl `4:1` three times.
- Expected: the column of the offending token (the AST already stores a JSON path to it).
- Actual: `t.loc` / `h.loc` of the statement is used.
- Location: src/mgl/semantic.cpp:234, :269; src/mgl/arrangement.cpp:147-173
- Fix: keep a SourceLocation per item/chord/value in the AST and pass it to the semantic sink.
- Acceptance test: semantic cases assert `mgl.sem.unknown_chord` at 4:20 for `HARMONY main { Am | Fmj7 | C | G }`; fails now (4:1).
- Dedup: covered:MG-735 (the census measures the locator quality Q2; no fix is scheduled there)

### F4-10 [minor] The same lex failure exits 4 or 5 depending on how many errors it produces
- Impact: scripts that test for exit 4 (parse) miss non-plan files: a UTF-16 file exits 4, a binary or Markdown file exits 5 because the `mgl.too_many_diagnostics` cap marker counts as a validation error. docs/mgl/README.md documents `[exit 5]` for a file that only has lex errors.
- Reproduction (run): `midigenesis mgl validate err/utf16.mgl` → exit 4 (2 `mgl.lex.invalid_utf8`); `midigenesis mgl validate err/junk_binary.mgl` → exit 5 (100 `mgl.lex.invalid_utf8` + `mgl.too_many_diagnostics`); `midigenesis mgl validate docs/samples/README.md` → exit 5 (100 `mgl.lex.unexpected_char` + cap).
- Expected: exit 4 for any document that fails lexing or parsing; one lex error then stop for an obviously non-MGL file (no 100-line flood).
- Actual: worst-class wins and the cap code is unclassified (validation).
- Location: src/mgl/exit_codes.cpp:9-15; src/mgl/diagnostic.cpp:94, :103
- Fix: classify `mgl.too_many_diagnostics` with the class of the diagnostics before it (or ignore it in cliExitCode); stop lexing after the first error when the first token is not `MGL`; update the README example to `[exit 4]`.
- Acceptance test: CLI test: validate a 2560-byte binary file; passes when exit is 4; fails now (5).
- Dedup: new

### F4-11 [minor] Unicode sharp/flat signs give a generic hint and cascade errors
- Impact: users copying chord charts with ♯ / ♭ get `non-ASCII character outside a string or comment (hint: names and keywords are ASCII; put free text in a quoted string)` plus `invalid key Identifier 'F'`, `unexpected Identifier '_MINOR'` and `invalid chord symbol 'm'`: 4-5 errors, none telling them to type `#` or `b`.
- Reproduction (run): `midigenesis mgl validate err/unicode_sharp.mgl` (`KEY F♯_MINOR`, `F♯m`) → observed: 5 errors as above, exit 4; same for `err/unicode_flat.mgl`.
- Expected: one error per sign: `mgl.lex.unicode_accidental: '♯' is not MGL; write '#' (F#m)` (and `♭` → `b`), and no cascade.
- Actual: generic message, cascades.
- Location: src/mgl/lexer.cpp:190
- Fix: special-case U+266F, U+266D, U+266E (and the double signs) in the lexer with a specific code and hint and treat the sign as `#`/`b` for recovery so later tokens parse.
- Acceptance test: parse/errors.json case `KEY F♯_MINOR` expecting exactly one diagnostic whose hint contains `#`; fails now (5 diagnostics, no `#`).
- Dedup: new

### F4-12 [minor] Duplicate diagnostics: the same problem reported twice under different codes, severities or counts
- Impact: `validate --lint` prints VOICING/CADENCE once as `mgl.compile.no_effect` and again as `lint.directive.no_effect`, theme loop once as `mgl.compile.theme_loop` and again as `lint.theme.loop_length` (one in "whole notes", the other in "bars"), then two different totals (`lint ... warnings=3` and `ok ... warnings=2`). Channel overflow is printed once as a warning and once as an error with the same code; a nested repeat count error is printed three times.
- Reproduction (run): `midigenesis mgl validate ex/grammar_2.mgl --lint` → observed: 5 warning lines for 3 problems, `lint ex/grammar_2.mgl errors=0 warnings=3` then `ok ex/grammar_2.mgl warnings=2`; `midigenesis mgl validate err/huge_sections.mgl` → `2020:1: warning mgl.arr.too_many_tracks` and `2020:1: error mgl.arr.too_many_tracks`; `err/repeat_huge.mgl` → 3 identical `4:1: error mgl.sem.range: repeat count 1000 is out of range`; MCP compile_candidate refusal text repeats its message (`mcp.compile.invalid: ... \n(root): mcp.compile.invalid: ...`).
- Expected: one line per problem; one summary line for `--lint`.
- Actual: duplicates as listed.
- Location: src/cli/mgl_cli.cpp:213-227; src/mgl/lint.cpp (directive and loop rules re-emit compile warnings); src/mgl/arrangement.cpp (too_many_tracks warning + error)
- Fix: in `--lint` mode drop validation diagnostics that a lint rule re-emits (or vice versa) and print one summary `ok|lint FILE errors=E warnings=W`; emit too_many_tracks once as an error; dedupe identical (code, line, column, message).
- Acceptance test: CLI test on grammar_2 example with `--lint` expecting exactly 3 warning lines and one summary line; fails now (5 + 2).
- Dedup: new

### F4-13 [minor] A header-only plan validates, compiles, imports and is stored as an empty song with exit 0
- Impact: an accidentally truncated plan (`MGL 1` only, or one whose sections were deleted) becomes an empty workspace or candidate; only the legacy compile prints a note; ws import and MCP compile_candidate (`"notes": 0, "warnings": 0`) say nothing.
- Reproduction (run): `midigenesis mgl validate err/header_only.mgl` → `ok ... warnings=0 notes=0`; `midigenesis_ws import err/header_only.mgl --into ws/header_only --format mgl` → `imported mgl header_only.mgl as version #2 ...` (exit 0, no note); MCP compile_candidate → `"notes": 0, "sections": 0, "warnings": 0`.
- Expected: validate warns (not only the compile note) `mgl.compile.no_sections`, and import/compile_candidate surface it.
- Actual: note only in `mgl compile`.
- Location: src/mgl/compiler.cpp (no_sections is a note); src/workspace/legacy_import.cpp:193-194 (only warnings forwarded)
- Fix: raise `mgl.compile.no_sections` to a warning and forward notes and warnings in the ws import report.
- Acceptance test: ws import of a header-only plan prints `mgl.compile.no_sections`; fails now.
- Dedup: new

### F4-14 [minor] Decompile of a compiled pickup plan fails
- Impact: MGL -> MIDI -> MGL round trip breaks for a plan whose notes sit in the pickup and whose sections are otherwise empty; the README promises decompile reproduces a MIDI file exactly.
- Reproduction (run): `midigenesis mgl compile err/pickup_patch.mgl --out cmp/pp.mid` (`wrote ... notes=1 bars=3`) then `midigenesis mgl decompile cmp/pp.mid` → observed: `/meters/1/bar: error mgl.time.beyond_end: meter at bar 2 lies after the plan end (bar 1)` exit 5.
- Expected: a plan with PICKUP (or METER 1/4) and filler sections up to the file's last bar.
- Actual: the filler section stops at the last note, the meter change after it is refused.
- Location: src/mgl/decompiler.cpp (section fill ends at the last note; does not extend to meter/tempo events)
- Fix: extend the tail filler section to cover the last meter/tempo event and the time map's last bar; decompile a 1/4 first bar as `PICKUP 1/4`.
- Acceptance test: decompile round trip of err/pickup_patch.mgl compiles back to identical notes; fails now (exit 5).
- Dedup: new (MG-665 covers overlapping notes only)

### F4-15 [minor] The guide examples given to models trigger lint warnings
- Impact: 10 of the 14 documented examples (and the sample morning_canon) fail the lint the same guide recommends: `lint.register.missing` on most engine tracks, and the pickup example has 6 warnings. Models learn the patterns the lint then flags, which costs repair turns.
- Reproduction (run): `for f in ex/*.mgl; do midigenesis mgl validate $f --lint; done` → observed: e.g. `model-reference_1.mgl: 10:1: warning lint.register.missing: track 'KEYS' runs engine comp_block without REGISTER`, `model-reference_8.mgl ... lint ... warnings=6`.
- Expected: reference examples are lint-clean (or carry the REGISTER bands the lint asks for).
- Actual: warnings on 10/14.
- Location: src/mgl/examples.cpp (examples source of model-reference.md); docs/mgl/grammar.md examples
- Fix: add REGISTER bands to engine tracks in the examples, fix the pickup example (F4-04), regenerate model-reference.md; add a docs check that runs `validate --lint` on every example and fails on lint warnings.
- Acceptance test: docs checker extension `docs.mgl_examples_lint_clean`; passes when every example lints with 0 warnings; fails now.
- Dedup: new

### F4-16 [polish] Flats written in the plan are printed as sharps
- Impact: in KEY Bb_MAJOR a theme written `Bb4` is reported by the lint as `A#4`, and decompile writes `A#4`, `D#2` into plans in flat keys; readers must translate.
- Reproduction (run): `midigenesis mgl validate ex/model-reference_8.mgl --lint` → observed: `THEME TUNE note 2 (A#4) falls on a strong beat over F`; `midigenesis mgl decompile cmp/model-reference_8.mid` → `NOTE A#4 AT BAR 2 BEAT 2`, also `TEMPO 72.00002880001152`.
- Expected: spelling from the key (Bb4) and tempo rounded to the plan's precision (72).
- Actual: fixed sharp table; raw microsecond conversion.
- Location: src/mgl/lint.cpp:78-80 (pitchName); src/mgl/decompiler.cpp (pitch and tempo printing)
- Fix: spell pitch classes from the key signature (flat keys use flats); round decompiled tempo to 3 decimals when the round trip gives the same microseconds per quarter.
- Acceptance test: lint finding text for the pickup example contains `Bb4`; decompile prints `TEMPO 72`; fails now.
- Dedup: new

### F4-17 [polish] CLI usage and file messages do not match the guide
- Impact: `midigenesis mgl` usage lists `mgl validate PLAN` without `--lint [--json]` (documented in docs/mgl/README.md); `mgl format --help` says `error: unknown option --help`; a directory passed as PLAN says `cannot read 'err' (no such file)`; `format` to stdout writes CRLF while `--out` and MCP write LF.
- Reproduction (run): `midigenesis mgl` → `midigenesis mgl validate PLAN`; `midigenesis mgl validate err` → `error: cannot read 'err' (no such file)` exit 3; `midigenesis mgl format ex/morning_canon.mgl > fmt/redir.mgl; file fmt/redir.mgl` → `with CRLF line terminators`.
- Expected: usage matches README; `--help` prints usage with exit 0; "is a directory"; LF on stdout (binary mode).
- Actual: as observed.
- Location: src/cli/mgl_cli.cpp:46 (usage text), readInput error text, stdout text mode
- Fix: add `[--lint [--json]]` to the usage line, accept `--help`, report directories distinctly, set stdout to binary for format output.
- Acceptance test: CLI test comparing `midigenesis mgl` usage with the README command block; fails now.
- Dedup: new

## Leads

### L4-01 Studio MGL editor shows the fix hint only as a tooltip
- Suspicion: src/gui/mgl_editor.cpp:265-266 puts `formatDiagnostic(d)` in the list and the hint only in `setToolTip`; keyboard and screen-reader users may never reach the hint (formatDiagnostic may or may not include it), and error underlines use red/orange colour only (:280).
- Why not verified: did not drive the studio window (offscreen run of the editor panel not set up in this pass).
- What would verify it: mg_qt_tests MGL editor case reading the list item text and accessible description for an unknown-engine plan; check whether the hint text is present without hover.

### L4-02 MCP source limit (256 KiB) is a quarter of the CLI/import limit (1 MiB); empty source gives a schema error
- Suspicion: plans between 256 KiB and 1 MiB validate in the CLI and import, but MCP refuses them with `mcp.tool.invalid_arguments` (schema maxLength 262144); an empty source returns `/source: string shorter than minLength 1` instead of `mgl.parse.missing_header`. A 2.6 MB request is refused at the transport (`-32700 Parse error: message exceeds 1 MiB`, id null), so the caller cannot match it to its request.
- Why not verified: only the empty and 2.6 MB cases were run; no 300 KiB plan tried.
- What would verify it: a 300 KiB valid plan through CLI validate (exit 0) and MCP mgl.validate (expect a schema refusal); decide one documented limit.

### L4-03 Lint theme rules ignore PICKUP offsets
- Suspicion: checkThemeBars (src/mgl/lint.cpp:372-405) counts bars from offset 0 regardless of PICKUP; if F4-04 is fixed by starting the theme in the pickup, these rules will report false bar-sum and bar-line findings.
- Why not verified: depends on the F4-04 design choice.
- What would verify it: after F4-04, lint the pickup example and expect no bar_sum/barline findings.

## Environment notes
- All programs ran from out/rp178/bin with the Qt bin on PATH, APPDATA/LOCALAPPDATA/USERPROFILE/HOME/TEMP/TMP under out/rp178/area4/profile, `QT_QPA_PLATFORM=offscreen`, every run under `timeout 120` (no run came near the limit; the 2.6 MB and 2000-section plans finish in under 2 s). No network, no provider, no key file.
- MCP compile_candidate needs `--grant candidate.write`; it was granted only to a session-only project in the stdio process (nothing written outside the process).
- Workspaces created by `midigenesis_ws import` are under out/rp178/area4/ws/.
- The studio window was not launched; W4-15 is code-only.
- The `midigenesis_mcp` stderr says `legacy session initialized at 2025-11-25` (a protocol version printed as if it were a date); outside area 4, noted for area 5/6 auditors.
