"""Round 6 design block A10: recorded LLM plans (phase AD, theme T31).

Lead decision D3 (2026-12-03): every Round 6 statement about LLM-written plans is measured on data that already exist,
read through one recorded-plan corpus loader (R6-220), with no provider call. Feature ids R6-198 (moved here from
phase G with its entry E56), R6-220..R6-227; experiments E56..E61. M-numbers refer to the D3 list:
M1 LLM plan vs parser-only arms (E57, with the M4 shuffled-brief null and the M5 random valid-plan baseline as
secondaries), M2 constructs, M3 seed variance, M6 repair funnel and M10 recompile census (E58), M7 and M11
paper-concession reruns (E60, with the decompiler fix R6-224), M8 trivial-generator controls (E59), M9 independent
fixtures (folded into R6-004 as a sealed holdout set), M12 operator-authored arm (E61, optional, never blocking).

Review 3 (2026-12-03, lead decisions F1-F5): the entries on units X8 already analysed (the 183 accepted plans and the 30
tuning prompts) are weight `reanalysis`: descriptive, no family, never move a claim (E56, E57, E58), and each states the
known X8 counts. New units come from the held-out prompts: E63 (the "E57b" of the decisions) measures the parser-only
route on the 10 MG-145 holdout prompts P031..P040 (docs/lab/engineering/protocol/prompts/holdout.json: committed and
visible, so new units but not sealed ones; file hash fixed by holdout_sha256 in
docs/lab/engineering/protocol/preregistration-v1.json; never used by an MG-286 cell) and on the R6-004 sealed briefs, which R6-235 unseals after the R6-230 evidence build freeze. E58 classifies every
recorded-vs-current mismatch by cause on the evidence build. E59 is per provider with one import path for every arm.
E60 is split into E60 (X4c stale-base refusal, by_construction), E64 (X6b), E65 (X2c) and E66 (X5 rerun), one feature
each (R6-225, R6-228, R6-229, R6-236). E61 stays optional: the only entry that needs new model output (from the desktop
operator session), so it is outside the autonomous pass.
Main baseline (c7f9ed1c, 2026-12-03): section and prompt key estimates read notes only (5133b933); no automatic resend
of uncertain outcomes and a pinned Claude model (3196e3e5, 62e208aa); audit format v2 with per-call latency and raw stop
reason (71c309d2); the prompt key-parser fix for hyphenated accidentals and bare tonics is in progress on branch
fix/r5-prompt-key-parser (not merged); whether it is in the evidence build is recorded by R6-230.

Data read at C:/GIT/MidiGenesis (main, 2026-12-03), all committed and read-only:
- .autonomy/evidence/MG-286/real-claude-20261201T2103Z/ (cells.jsonl: claude-direct-mgl 56 cells, 54 ok;
  claude-tools 55 cells, 55 ok; A4 54 cells; model claude-opus-5-5; seeds 2026 and 7; mgl/ with 109 accepted plan
  files; wire.jsonl; result.json). Every cell carries arm, prompt, seed, status, mgl_sha256, midi_sha256, requests,
  repairs, input_tokens, output_tokens, millis and stop_reasons.
- .autonomy/evidence/MG-286/real-qwen-ctx66048-20261202T0220Z/ (local-llm 59 cells, 46 ok; local-llm-tools 59 cells,
  28 ok; seeds 2026, 7 and 99; mgl/ with 74 accepted plan files).
- .autonomy/evidence/MG-286/real-comparative-report-20261202.json: arms A0-A3 at 90 cells each with outcomes O1-O5
  and midi_sha256 only, so stated-attribute adherence of the recorded A0-A3 cells is not estimable (X8, RP-164).
- .autonomy/evidence/MG-642/real-song/ (stages/*.json including S1.turn1.refused.json, wire-claude.jsonl,
  wire-qwen.jsonl) and the MG-375 real-* directories.
- Prompts: docs/lab/engineering/protocol/prompts/tuning.json (30 prompts P001..P030 with text and genre and tempo
  hints) and docs/lab/engineering/protocol/prompts/holdout.json (10 held-out prompts P031..P040, same schema).
Prior exploratory result (docs/lab/paper/exp/x8-results.md, RP-164, pinned build): all 183 accepted plans validate,
compile and rerun byte-identically and equal the recorded midi_sha256 (0 drift); 181 of 183 roundtrip identically (2
local-llm-tools plans lose 8 notes to `mgl.decompile.overlap`, src/mgl/decompiler.cpp); the parser-only stand-ins
P-text and P-hint met the stated key in 20 of 30 prompts at seed 2026 (misses: hyphenated accidentals and bare tonics);
MGL has no genre field; at seed 2026 claude-direct-mgl vs P-text gave key discordant pairs b = 10, c = 2 (P-hint has the
same key outcomes); tempo, key and metre were met per-protocol by 100% of both Claude arms' plans, and the ITT difference
comes only from the 2 failed claude-direct-mgl cells at seed 2026. E57 is therefore a descriptive re-measurement on the
evidence build with a non-circular key check, never a confirmation.
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, CHECK

PH.update({"AD": "Round 6 recorded LLM plans"})
THEMES.update({"T31": "Recorded LLM plans"})

MG286 = ".autonomy/evidence/MG-286/"
CL = MG286 + "real-claude-20261201T2103Z/"
QW = MG286 + "real-qwen-ctx66048-20261202T0220Z/"
PROMPTS = "docs/lab/engineering/protocol/prompts/tuning.json"
HOLDOUT = "docs/lab/engineering/protocol/prompts/holdout.json"
PREREG = "docs/lab/engineering/protocol/preregistration-v1.json"
HATTR = "scripts/r6/corpus/holdout_attributes.json"
LOADER = "scripts/r6/corpus/loader.py"
ATTR = "scripts/r6/corpus/prompt_attributes.json"
X8 = "docs/lab/paper/exp/x8-results.md"
REC = ("Recorded data only, read through the R6-220 corpus loader (" + LOADER + ") with every plan file checked against "
       "its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are "
       "data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted "
       "with each other.")
REC_SEEDS = ("Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from "
             "the 20261203 family listed in the manifest; run on the R6-230 evidence build (source commit, preset, "
             "compiler full version and flags, engine version; binary sha256 informational, R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.")
REC_EXCL = ("Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 "
            "differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.")
RUNNER = ("Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E{n}`), which checks the frozen "
          "entry hash, refuses a build other than the R6-230 evidence build (`not_run: wrong_build`), reads recorded data "
          "only through the R6-220 loader, calls only `midigenesis_ws studio` commands "
          "(R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file "
          "with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links "
          "Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema "
          "(one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the "
          "outcome word before the registered run.")

# ---------------------------------------------------------------- theme
th("T31", "C01-R1, C01-R2, C01-R3, C02-R4, C05-R1, C06-R1, C11-R1, C12-R1, C13-R1, C07-R1, C08-R1",
   "The paper's statements about LLM-written plans are re-described on the plans the models actually wrote in MG-286 "
   "and MG-642, at zero cost and labelled as re-analysis of data X8 already examined (E56, E57, E58: descriptive, no "
   "claim moves); new evidence comes from units no one has analysed: the parser-only route carries the attributes a "
   "held-out prompt states into the realisation on phrasings it was never tuned on (E63, the MG-145 holdout prompts and "
   "the R6-004 sealed briefs), the composite separates real songs from trivial generators with one import path for "
   "every arm (E59), and the concessions of the paper audit are re-measured with their missing controls (E60, E64, "
   "E65, E66).",
   "Matched-brief satisfaction of the parser-only route on held-out prompts is not above the deranged-brief null "
   "(E63); the composite cannot separate trivial generators from real songs (E59); a recorded plan realises "
   "differently on the evidence build for a cause no listed feature explains (E58, reported, not a claim test).",
   "Parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (R6-011); grammar-sampled random valid "
   "plans; a derangement of prompts as a shuffled-brief null; constant, arpeggio and random-note generators imported "
   "through the same path as the references.",
   OFF,
   "Round 5 recorded 183 accepted LLM plans, but the paper's model statements rest on outcome scores O1-O5 whose "
   "attribute adherence cannot be recomputed for A0-A3, and the X8 exploratory pass already measured what the plans "
   "show; only held-out prompts and new controls can add evidence.",
   "Support: C01-R3 may cite parser-only coverage on held-out phrasings and C13-R1 the trivial-generator separation of "
   "the composite; the recorded-plan re-analyses are described with the X8 counts and never move a claim. Null: no "
   "difference distinguished at the stated MDE. Contrary: the parser-only route does not carry stated attributes on "
   "held-out phrasings, and C01-R3 is narrowed to the tuning phrasings.")

# ---------------------------------------------------------------- AD features
F(220, "Recorded-plan corpus loader and source census", "AD", [R + "001"], "T31", "build", "offline",
  ["C12-R1", "C11-R1", "C05-R1"], [],
  [LOADER, "scripts/r6/corpus/sources.json", ATTR, HATTR, "tests/r6/corpus/",
   "docs/lab/round6/results/corpus-census.json"],
  "One stdlib Python loader (`python -I`) that is the only reader of recorded LLM data in Round 6: it yields one "
  "deduplicated record per recorded call or cell with source, provider, recorded model id and date, arm, prompt, seed, "
  "status, mgl_sha256, midi_sha256, requests, repairs, tokens, millis and stop reasons, from the sources listed in "
  "sources.json: " + CL + " and " + QW + " (cells.jsonl, mgl/, wire.jsonl, result.json), " + MG286 +
  "real-comparative-report-20261202.json and real-run-meta.json, the MG-642 real-song stages and wire logs "
  "(.autonomy/evidence/MG-642/real-song/), the MG-375 real-* runs and the MG-201 real-client session. It verifies "
  "every plan file against its cell's mgl_sha256, grades each record bindable or unbindable (with the reason), and "
  "writes the source census (records per source, provider, arm, prompt and seed; accepted plans per arm; files whose "
  "hash differs) to corpus-census.json. The census also counts, per provider, calls whose stop reason is the output "
  "cap and the share of recorded output lengths the shipped default caps would truncate (red-team case RT-C12-1, "
  "upheld above 20%). It freezes " + ATTR + ": for each of the 30 tuning prompts in " + PROMPTS + " the stated "
  "attributes (tempo hint, key tonic, mode where stated, metre where stated, genre hint), written by rule from the "
  "prompt text and hints before any Round 6 scoring and pinned by sha256; and, by the same rule, " + HATTR + " for "
  "the 10 held-out prompts P031..P040 of " + HOLDOUT + " (committed prompts, not sealed files; their file hash is "
  "checked against holdout_sha256 in " + PREREG + ")",
  ["governance.r6_corpus_loader", "governance.r6_corpus_census"],
  "The census equals the X8 counts (183 accepted plans: 54, 55, 46 and 28 per LLM arm; 0 hash mismatches); every "
  "record is yielded once; a planted duplicate, a planted hash mismatch and a planted unknown source are handled as "
  "specified; the attribute sidecar states key for 30 prompts and metre for 2 (P021 6/8, P028 7/8); the holdout "
  "sidecar states key for 10 prompts; the holdout file hash equals the preregistered holdout_sha256; no MG-286 cell "
  "uses P031..P040",
  ["docs/lab/round6/results/corpus-census.json", ATTR, HATTR],
  "Behaviour: every Round 6 entry sees one verified, deduplicated recorded set and one frozen attribute table per "
  "prompt set.",
  "Any entry opens an evidence file directly, or the census differs from the files on disk.",
  "Committed MG-286, MG-375, MG-201 and MG-642 evidence (read-only); " + PROMPTS + "; " + HOLDOUT + ".",
  [("Why one loader?", "So E02, E13, E29, E44, E56-E61, E63-E66 and the critique entries count the same records; a "
    "governance test fails if any scripts/r6 file other than the loader opens a path under .autonomy/evidence/."),
   ("Attributes from the LLM's own plan?", "No: attributes come from the prompt text and hints only, by a written "
    "rule, so the score cannot read the plan being scored."),
   ("Holdout prompts used before?", "No MG-286 cell uses P031..P040 (checked by the census) and MG-286 never ran its "
    "sealed final evaluation; the prompts are committed and visible, so they are new units but not sealed ones."),
   ("A4 cells?", "Kept as records; they share mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, "
    "which the census states.")],
  "Python stdlib only under scripts/r6/corpus/ with `python -I`; no C++ or CMake, so the Qt-free core is untouched. "
  "Tests run the loader on a fixture tree copied from the cell and wire schemas and on the committed evidence, and "
  "compare the census with the X8 counts in " + X8 + ".")

F(235, "Holdout unseal and verification after the evidence build freeze", "AD", [R + "004", R + "230"], "T31",
  "research-only", "offline", [], [],
  ["tests/fixtures/r6/holdout/", "scripts/r6/corpus/unseal_holdout.py", "tests/r6/holdout/"],
  "Unseal the R6-004 M9 sealed holdout set (12 briefs with target sidecars and 12 MGL songs, authored by a separate "
  "session the lead started and kept by the lead outside the repository in a gitignored store, with only "
  "tests/fixtures/r6/holdout/sealed.sha256 committed before any registered run): after R6-230 has recorded the "
  "evidence build, copy the files into tests/fixtures/r6/holdout/, verify every file and the set against "
  "sealed.sha256 and record the unseal commit; a file whose hash differs is never repaired and makes the set unusable "
  "(`not_estimable: holdout_hash_mismatch` for the entries that use it). Users of the set: E63 (parser-only coverage "
  "on held-out phrasings), R6-148 and E43, whose primary runs on this set; no instrument or engine feature may depend "
  "on this feature",
  ["governance.r6_holdout_unsealed", "governance.r6_holdout_after_freeze"],
  "Every unsealed file matches sealed.sha256; the unseal commit descends from the R6-230 evidence build record; a "
  "planted hash mismatch is refused; no product or instrument feature lists this feature as a predecessor",
  ["tests/fixtures/r6/holdout/sealed.sha256", ".autonomy/evidence/<MG>/holdout-unseal.json"],
  "Behaviour: the only new sealed LLM-written units of the round reach the entries after the build is frozen, so no "
  "instrument was tuned on them.",
  "A sealed file changes, or the set is unsealed before R6-230.",
  "The sealed holdout files held by the lead; tests/fixtures/r6/holdout/sealed.sha256.",
  [("Who unseals?", "A feature agent, after R6-230; the lead hands over the files from the gitignored store."),
   ("Missing files?", "The entries that use the set record not_estimable with the reason; nothing else blocks.")],
  "Data plus a stdlib checker (`python -I`), no C++ or CMake, so the Qt-free core is untouched; the governance tests "
  "recompute the hashes and check the commit ancestry against the R6-230 record.")

F(198, "E56 descriptive re-analysis of the MG-286 recorded arms", "AD",
  [R + "002", R + "007", R + "009", R + "011", R + "061", R + "220"], "T31", "experiment", "offline",
  ["C05-R1", "C01-R2", "C02-R4", "C11-R1"], ["E56"],
  ["tests/r6/e56/", "docs/lab/round6/results/E-56/"],
  "Run E56 (weight reanalysis) on the recorded MG-286 cells read through the R6-220 loader, with no provider call: "
  "re-realise every accepted plan with its cell seed on the evidence build (`studio reproduce`, R6-009), score the "
  "realisation with `studio adherence` (R6-007, realised key from KeyEvidence::NotesOnly) against the prompt's stated "
  "attributes from the R6-220 sidecar, re-derive the A4 refined scores offline with `studio lab` (R6-011), and "
  "describe the recorded arms paired by prompt within provider, next to the X8 counts",
  ["research.r6_e56"],
  "Registered descriptive analysis ran on the stored cells with zero provider calls; integrity table and result "
  "recorded with manifest, the X8 counts and the stated limits",
  ["docs/lab/round6/results/E-56/result.md", "docs/lab/round6/results/E-56/manifest.json",
   "docs/lab/round6/results/E-56/integrity.json"],
  "See E56.", "See E56 null rule.",
  "Recorded MG-286 cells and plans via the R6-220 loader; " + PROMPTS + " and the R6-220 attribute sidecar.",
  [("Failed cells?", "Kept: intention-to-treat scores them 0; per-protocol (accepted plans only) is reported "
    "separately."),
   ("Why no test?", "X8 already analysed these plans (tempo, key and metre at 100% per-protocol for both Claude arms), "
    "so a test would confirm a known count; the entry is descriptive and moves no claim."),
   ("Claude vs Qwen?", "Descriptive only: different runs, dates, budgets and configurations; no comparison across "
    "providers.")],
  RUNNER.format(n=56))

F(221, "E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts", "AD",
  [R + "002", R + "007", R + "009", R + "011", R + "061", R + "166", R + "220"], "T31", "experiment", "offline",
  ["C01-R1", "C01-R2", "C02-R4", "C13-R1"], ["E57"],
  ["tests/r6/e57/", "scripts/r6/corpus/random_plans.py", "docs/lab/round6/results/E-57/"],
  "Run E57 (weight reanalysis): the accepted recorded plans of each LLM arm re-realised with their cell seeds "
  "(`studio reproduce`, R6-009) next to the parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines "
  "(`studio lab arm`, R6-011) on the same 30 tuning prompts and seeds, all scored by `studio adherence` (R6-007, "
  "KeyEvidence::NotesOnly) against the R6-220 attribute sidecar; plus a shuffled-brief control (every plan scored "
  "against a fixed derangement of the prompts) and a random valid-plan baseline (plans sampled from the R6-166 grammar "
  "export by a stdlib sampler, kept when `studio reproduce` compiles them without error); reported descriptively with "
  "the X8 discordant counts",
  ["research.r6_e57"],
  "Registered descriptive analysis ran; ITT and per-protocol counts recorded separately per provider with manifest "
  "and the X8 counts",
  ["docs/lab/round6/results/E-57/result.md", "docs/lab/round6/results/E-57/manifest.json",
   "docs/lab/round6/results/E-57/derangement.json"],
  "See E57.", "See E57 null rule.",
  "Recorded MG-286 plans via the R6-220 loader; the attribute sidecar; 30 random valid plans per seed from the "
  "R6-166 grammar (sampler seed 20261203).",
  [("Recorded A0-A3 outputs?", "Not estimable on stated attributes (only O1-O5 and a MIDI hash were kept); A0-A3 "
    "are re-run on the evidence build through R6-011 and labelled current-build engines, never the recorded arms."),
   ("Was the result seen before?", "Yes: X8 (RP-164) reported b = 10, c = 2 against P-text at seed 2026 on the same "
    "plans; the entry is descriptive, and the confirmatory test on new units is E63."),
   ("Key-parser fix?", "The fix in progress on fix/r5-prompt-key-parser changes the P-text and P-hint arms if it is in "
    "the evidence build; the result states which build ran (R6-230)."),
   ("Genre?", "Not estimable for LLM arms (MGL has no genre field); reported for the stand-ins only."),
   ("Derangement fixed?", "Yes: one derangement drawn with seed 20261203 and committed before the run.")],
  RUNNER.format(n=57) + " The random-plan sampler is a stdlib script that expands the R6-166 grammar JSON with a "
  "fixed seed; its output files and sha256 values are written before scoring.")

F(226, "E63 parser-only route on held-out phrasings", "AD",
  [R + "002", R + "007", R + "011", R + "061", R + "220", R + "235"], "T31", "experiment", "offline",
  ["C01-R3", "C01-R4"], ["E63"],
  ["tests/r6/e63/", "docs/lab/round6/results/E-63/"],
  "Run E63: the parser-only stand-in P-text (`studio lab arm`, R6-011, prompt text only, no hints) realises each of the "
  "10 held-out prompts P031..P040 of " + HOLDOUT + " (committed, never used by an MG-286 cell) and the 12 R6-004 sealed "
  "briefs unsealed by R6-235, with three seeds of the 20261203 family; `studio adherence` (R6-007, "
  "KeyEvidence::NotesOnly) scores each realisation against its own stated attributes (" + HATTR + " and the sealed "
  "briefs' sidecars) and against the attributes of a fixed derangement of the prompts (the registered null)",
  ["research.r6_e63"],
  "Registered analysis ran on the evidence build after the holdout unseal; raw p, MDE and the per-attribute table "
  "recorded with manifest",
  ["docs/lab/round6/results/E-63/result.md", "docs/lab/round6/results/E-63/manifest.json",
   "docs/lab/round6/results/E-63/derangement.json"],
  "See E63.", "See E63 null rule.",
  HOLDOUT + " (MG-145, hash in " + PREREG + "); the R6-004 sealed briefs; " + HATTR + ".",
  [("Why P-text and not P-hint?", "P-hint copies the tempo hint, which is also the scoring target, so its tempo is "
    "satisfied by construction; P-text reads only the prose."),
   ("Are the units sealed?", "The 12 R6-004 briefs are sealed until R6-235; the 10 holdout.json prompts are committed "
    "and visible (new units, not sealed), and the result reports both sources separately."),
   ("Derangement fixed?", "Yes: one derangement over the 22 prompts drawn with seed 20261203 and committed before the "
    "run.")],
  RUNNER.format(n=63))

F(222, "E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance", "AD",
  [R + "002", R + "003", R + "005", R + "007", R + "009", R + "061", R + "166", R + "220"], "T31", "experiment",
  "offline", ["C20-R2", "C01-R2", "C06-R1", "C11-R1"], ["E58"],
  ["tests/r6/e58/", "docs/lab/round6/results/E-58/"],
  "Run E58 (weight reanalysis) on all accepted recorded plans on the evidence build: recompile each and compare with "
  "the recorded midi_sha256, classifying every mismatch by the cause list frozen in E58 before the run (R6-013 CADENCE "
  "realisation, R6-015 energy and density fix, export version-1 re-encoding as found by X8, any other engine-version "
  "change recorded by R6-003); count the MGL constructs each arm uses against the productions of the R6-166 grammar "
  "export; tabulate the repair funnel per arm (requests, repair turns, final status) from the cells; and re-realise "
  "each plan with five extra engine seeds to split metric and adherence variance into prompt and engine-seed parts",
  ["research.r6_e58"], "Registered descriptive analysis ran; counts and the mismatch-by-cause table recorded with "
  "manifest",
  ["docs/lab/round6/results/E-58/result.md", "docs/lab/round6/results/E-58/constructs.json",
   "docs/lab/round6/results/E-58/funnel.json", "docs/lab/round6/results/E-58/drift-causes.json"],
  "See E58.", "See E58 null rule.", "All accepted recorded plans via the R6-220 loader; R6-166 grammar export.",
  [("Drift found?", "Expected for plans whose constructs a Round 6 feature changed; every mismatch is classified by a "
    "listed cause with the first differing event, and only unexplained mismatches are reported against C20-R2."),
   ("LLM-sample variance?", "One recorded sample per cell: the two Claude cells per prompt differ in both sample and "
    "seed, so the LLM-sample component is reported only as a descriptive residual and marked not_estimable as a "
    "separate quantity."),
   ("Construct parser?", "Statement keywords from the R6-166 grammar export, not a hand list.")],
  RUNNER.format(n=58))

F(223, "E59 trivial-generator controls for the headline metrics, per provider and one import path", "AD",
  [R + "002", R + "004", R + "005", R + "006", R + "061", R + "069", R + "220"], "T31", "experiment", "offline",
  ["C13-R1", "C13-R2", "C02-R4"], ["E59"],
  ["tests/r6/e59/", "scripts/r6/controls/trivial.py", "docs/lab/round6/results/E-59/"],
  "Run E59: a stdlib script writes three trivial generators as SMF (a constant repeated chord, a diatonic arpeggio "
  "loop and uniform random notes, each at the R6-004 songs' lengths and tempi); every arm, references included (the "
  "R6-004 songs and the re-realised recorded plans exported to SMF), is imported into a fresh workspace through the "
  "same legacy MIDI import (src/workspace/legacy_import.cpp) and scored with `studio analyze` (R6-069) and the R6-005 "
  "metric report; the metric directions come from the R6-006 cards",
  ["research.r6_e59"], "Registered analysis ran; per-metric separation recorded per reference set with manifest",
  ["docs/lab/round6/results/E-59/result.md", "docs/lab/round6/results/E-59/per-metric.json"],
  "See E59.", "See E59 null rule.",
  FIX + "; recorded plans via the R6-220 loader; trivial controls from scripts/r6/controls/trivial.py (seed 20261203).",
  [("Why trivial generators?", "A metric that ranks a constant chord or random notes like a song carries no "
    "information about songs; this is the known-bad control the paper audit asked for."),
   ("Why one import path?", "The legacy import has no sections and no chord map; scoring natively compiled references "
    "against imported controls would separate representation, not music."),
   ("Which metrics are headline?", "The composite (primary) and every metric the paper cites, listed in the entry "
    "before the run.")],
  RUNNER.format(n=59) + " The control generator is a stdlib script whose output sha256 values are written before "
  "scoring.")

F(224, "Lossless decompile of same-pitch overlapping notes", "AD", [R + "001"], "T8", "build", "offline",
  ["C08-R1", "C01-R2"], [],
  ["src/mgl/decompiler.cpp", "tests/mgl/"],
  "src/mgl/decompiler.cpp today drops a note that overlaps an earlier note of the same pitch on the same track and "
  "reports `mgl.decompile.overlap` (X8: 8 notes lost in 2 of 183 recorded plans). Decompile such notes without loss: "
  "the overlapping note goes to an overflow lane of the same track (a sibling TRACK with the same instrument and "
  "role, named `<track>_overlap`), so compile(decompile(x)) has the same note events as x; `mgl.decompile.overlap` "
  "becomes a note naming the overflow lane instead of a drop. If engineering lands an equivalent fix first, this "
  "feature reduces to its tests",
  ["mgl.r6_decompile_overlap_lossless", "mgl.decompile"],
  "The two X8 plans with overlaps roundtrip with identical note events; a planted same-pitch overlap fixture "
  "roundtrips identically; all existing decompile tests pass unchanged or with an explicit version note",
  ["ctest -R mgl.r6_decompile_overlap_lossless log"],
  "Behaviour: the decompiler loses no note event.",
  "Any note event lost or added on the overlap fixtures.",
  "Planted overlap fixtures plus the two X8 plans (qwen local-llm-tools P012 seed 2026 and P025 seed 7).",
  [("Why a sibling track?", "The decompiler drops the later note today because a same-pitch overlap on one track is "
    "ambiguous as MIDI note on and off pairs (src/mgl/decompiler.cpp, `mgl.decompile.overlap`); a sibling lane keeps the "
    "instrument and role without a new language construct."),
   ("Old output changes?", "Only for inputs that had overlaps, which were lossy before; recorded fixture hashes of "
    "other inputs stay unchanged.")],
  "Change in mg_core only (src/mgl/decompiler.cpp, Qt-free); no new language construct and no CMake change. Tests: "
  "a new ctest with planted overlaps and the two X8 plans copied as fixtures, plus the existing mgl decompile tests.")


EDIT_RUNNER = RUNNER.format(n=60).split(" Test approach:")[0]

F(225, "E60 X4c stale-base refusal on planted edit cases", "AD",
  [R + "002", R + "004", R + "061", R + "067"], "T31", "experiment", "offline", ["C07-R1"], ["E60"],
  ["tests/r6/e60/", "docs/lab/round6/results/E-60/"],
  "Run E60 (weight by_construction), the X4 rerun the paper audit (docs/lab/paper/adversarial-review.md) asked for: "
  "planted edit cases frozen in cases.json before the run (control, stale-but-non-conflicting, stale-conflicting), "
  "randomised class order per workspace, run through `studio do` and the R6-067 edit-op commands; the stale-base "
  "refusal rate is reported as the documented property of src/workspace/service.cpp (every change whose base token "
  "differs from the branch head is refused as `ws.service.stale`); lock-grain false refusals are E06's, not repeated",
  ["research.r6_e60"], "Registered run ended; refusal counts per class recorded with manifest and the documented "
  "property stated",
  ["docs/lab/round6/results/E-60/result.md", "docs/lab/round6/results/E-60/cases.json"],
  "See E60.", "See E60 null rule.", FIX + "; planted edit cases frozen in cases.json before the run.",
  [("Why by_construction?", "service.cpp compares the whole branch head, so a stale base is refused whether or not it "
    "conflicts; the rate 1.0 is a design property, reported as such, never as a measured false-refusal rate."),
   ("Same cases as E06?", "No: E06 measures lock and scope refusals with fresh bases; E60 only the stale-base path.")],
  EDIT_RUNNER + " Test approach: the research ctest builds a two-workspace fixture with one planted case per class and "
  "checks that the stale cases are refused with `ws.service.stale`, the control commits and the result schema holds.")

F(228, "E64 X6b metric null control and graded perturbations on varied material", "AD",
  [R + "002", R + "004", R + "005", R + "061", R + "069"], "T31", "experiment", "offline", ["C13-R1", "C13-R4"],
  ["E64"], ["tests/r6/e64/", "docs/lab/round6/results/E-64/"],
  "Run E64 (weight check), the X6 rerun with the controls the audit found missing: a null control (re-serialise only; "
  "no registry metric may move) and three graded perturbation strengths on the R6-004 songs, with the metrics expected "
  "to move listed before the run; scored with `studio analyze` (R6-069) and the R6-005 report",
  ["research.r6_e64"], "Registered run ended; null-control count and graded table recorded with manifest",
  ["docs/lab/round6/results/E-64/result.md", "docs/lab/round6/results/E-64/perturbations.json"],
  "See E64.", "See E64 null rule.", FIX + "; perturbation scripts and strengths frozen before the run.",
  [("Why R6-004 songs and not the recorded plans?", "The recorded plans are units X8 already analysed; the R6-004 songs "
    "are varied, new material and avoid the fallback-preset concentration of X6."),
   ("Expected metrics?", "Listed per perturbation in the entry before the run.")],
  EDIT_RUNNER.replace("E60", "E64") + " Test approach: the research ctest runs the entry on two fixture songs with one "
  "planted perturbation each and checks the manifest fields, the result schema and the outcome word.")

F(229, "E65 X2c adherence over the non-default genre presets", "AD",
  [R + "002", R + "004", R + "007", R + "061"], "T31", "experiment", "offline", ["C02-R4", "C01-R1"], ["E65"],
  ["tests/r6/e65/", "docs/lab/round6/results/E-65/"],
  "Run E65 (weight check), the X2 rerun beyond the fallback preset: for each of the 23 non-default genre presets, the "
  "R6-004 briefs re-targeted to that preset are realised offline and scored with `studio adherence` (R6-007); the "
  "check fails on any silent fallback to another preset",
  ["research.r6_e65"], "Registered run ended; per-preset adherence and fallback counts recorded with manifest",
  ["docs/lab/round6/results/E-65/result.md", "docs/lab/round6/results/E-65/per-preset.json"],
  "See E65.", "See E65 null rule.", FIX + "; the 23 non-default genre presets of the evidence build.",
  [("Why a check?", "Realisation is deterministic on a frozen set; the invariant is that a named preset is used, "
    "never silently replaced; per-preset pass rates are descriptive.")],
  EDIT_RUNNER.replace("E60", "E65") + " Test approach: the research ctest runs the entry on two presets and two briefs "
  "and checks the manifest fields, the result schema and the outcome word.")

F(236, "E66 X5 roundtrip rerun after the lossless decompile fix", "AD",
  [R + "002", R + "004", R + "009", R + "061", R + "220", R + "224"], "T31", "experiment", "offline",
  ["C08-R1", "C08-R2"], ["E66"],
  ["tests/r6/e66/", "docs/lab/round6/results/E-66/"],
  "Run E66 (weight check): compile, decompile, compile and MIDI export with re-import (note events, tempo and metre "
  "maps) on the R6-004 songs and the accepted recorded plans, on the evidence build that includes R6-224",
  ["research.r6_e66"], "Registered run ended; loss and map-difference counts recorded with manifest",
  ["docs/lab/round6/results/E-66/result.md", "docs/lab/round6/results/E-66/roundtrip.json"],
  "See E66.", "See E66 null rule.", FIX + "; recorded plans via the R6-220 loader.",
  [("Overlap with E07?", "E07 covers engine fixtures and two comparison methods; E66 is the X5 rerun after R6-224 on "
    "the recorded plans that lost notes in X8.")],
  RUNNER.format(n=66))

F(227, "E61 operator-authored plans vs direct note lists (optional)", "AD",
  [R + "002", R + "007", R + "009", R + "061", R + "181", R + "220"], "T31", "experiment", "offline",
  ["C01-R1", "C01-R2"], ["E61"],
  ["tests/r6/e61/", "docs/lab/round6/results/E-61/"],
  "Optional and non-blocking, and the only Round 6 entry that needs new model output: a Claude desktop operator "
  "session (started outside the autonomous pass) following the R6-181 guide writes, for each of the 30 tuning "
  "prompts, one MGL plan and one direct note list (JSON notes rendered to SMF by a stdlib script and imported with the "
  "legacy MIDI import); the operator session never sees the attribute sidecar or the scoring, and the scoring runs "
  "afterwards through the R6-002 runner in a different session with `studio adherence` (R6-007). Labelled with the "
  "session's model id and date, never pooled with the recorded API arms; no API spend. The outcome may be not_run "
  "without blocking any feature, the pack or the round (exempt from the P6 rule that not_run blocks)",
  ["research.r6_e61"], "Ran or recorded as not_run with its reason; never a predecessor of the evidence pack or the round integration",
  ["docs/lab/round6/results/E-61/result.md"],
  "See E61.", "See E61 null rule.", "30 tuning prompts and the R6-220 attribute sidecar; operator-written files.",
  [("Why optional?", "It needs new model output from an operator session, which no feature agent can produce; "
    "nothing in the Round 6 pass depends on it."),
   ("Pooled with API arms?", "Never; it is a separate, labelled arm.")],
  RUNNER.format(n=61), optional=True)

# ---------------------------------------------------------------- AD experiments
X(56, "Descriptive re-analysis of the MG-286 recorded arms (P001..P030)",
  "On the 30 MG-286 prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct "
  "plan plus the offline MG-281 refinement) and the recorded Qwen arms (direct MGL, MGL with tools) compare on the "
  "stated-attribute adherence of their re-realised accepted plans, re-described on the evidence build?",
  ["C05-R1", "C01-R2", "C02-R4", "C11-R1"], ["R6-198"],
  "Re-analysis of units X8 already examined (weight reanalysis; descriptive, no family, moves no claim). " + REC +
  " Known X8 counts, stated before the run: tempo, key and metre were met per-protocol by 100% of the accepted plans "
  "of both Claude arms; claude-direct-mgl has 28 ok and 2 failed cells at seed 2026 and claude-tools 30 ok, so the ITT "
  "difference between the Claude arms comes only from those 2 failed cells. An accepted plan is a cell with `status "
  "== ok` and a non-empty mgl_sha256 (the cells' `accepted` field counts refinement proposals and is never used). Each "
  "accepted plan is re-realised with its cell seed on the evidence build (R6-009) and scored by R6-007 "
  "(KeyEvidence::NotesOnly) against the R6-220 attribute sidecar. A4 shares its mgl_sha256 with the claude-direct-mgl "
  "cell of the same prompt and seed, so plan-level A4 adherence equals direct by construction; the A4 description uses "
  "the score-level fields of the refined score re-derived with R6-011. Pairings within provider: claude-tools vs "
  "claude-direct-mgl, A4 vs claude-direct-mgl, local-llm-tools vs local-llm.",
  "Unit = prompt (mean over the seeds present), n = 30 per provider; descriptive only. Limits: one model version per "
  "provider, one date each, one prompt kit, uneven Qwen seeds, units seen by X8.",
  "Prompt-level R6-007 adherence pass rate per arm and the paired difference claude-tools minus claude-direct-mgl, "
  "intention-to-treat (a cell without an accepted plan scores 0), with the per-protocol version beside it.",
  "Accepted-plan rate per arm; A4 vs claude-direct-mgl on score-level fields; local-llm-tools vs local-llm (ITT and "
  "per-protocol); integrity census (mgl_sha256 matches); Claude and Qwen descriptive tables, never compared.",
  "Descriptive: paired prompt-level differences with Hodges-Lehmann shift and percentile bootstrap 95% CI (10,000, "
  "seed 20261203, prompts resampled) as a description of these units; no hypothesis test, no family; agreement with the "
  "X8 counts stated.",
  "Fixed n (the stored cells); single pass; no new calls.", "offline",
  "Not applicable for a re-analysis; a re-realised count that differs from X8 is reported with its cause (E58).",
  "C05-R1 may describe the recorded-arm adherence of tools vs direct MGL for claude-opus-5-5 with the MG-286 prompt "
  "kit, as a re-analysis of the X8 units; no claim status changes.",
  "Reported as the X8 counts re-described on the evidence build.",
  "A count that contradicts X8 is reported with its cause; no claim status changes.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="reanalysis", methods=["hodges_lehmann", "percentile_bootstrap_ci"],
  fallback="descriptive", moves=[])

X(57, "LLM plan plus engines vs the parser-only route on the tuning prompts (descriptive re-measurement)",
  "On the same 30 tuning prompts and seeds, how often does a recorded LLM-written MGL plan realised by the offline "
  "engines meet the prompt's stated key compared with the parser-only route on the evidence build, and how much does "
  "its adherence drop when it is scored against another prompt's brief?",
  ["C01-R1", "C01-R2", "C02-R4", "C13-R1"], ["R6-221"],
  "Re-analysis of units X8 already examined (weight reanalysis; descriptive, no family, moves no claim; the "
  "confirmatory test on new units is E63). " + REC + " Known X8 counts, stated before the run: at seed 2026, key "
  "discordant pairs claude-direct-mgl vs P-text b = 10, c = 2, and P-hint has the same key outcomes as P-text (the hint "
  "never changes the key); P-text and P-hint met the stated key in 20 of 30 prompts (misses: hyphenated accidentals "
  "and bare tonics). Arms per provider: the LLM arms (claude-direct-mgl, claude-tools; local-llm, local-llm-tools), "
  "each accepted plan re-realised with its cell seed (R6-009). Parser-only stand-ins on the evidence build (R6-011): "
  "P-text (the prompt text alone) and P-hint (adds the tempo hint and, when the genre hint names a preset, the "
  "preset), as in X8 (" + X8 + "); the key-parser fix in progress on fix/r5-prompt-key-parser changes them if it is in "
  "the evidence build, which R6-230 records; and A0-A3 re-run through bench::generateArm as current-build engines, "
  "never as the recorded arms. Controls: shuffled-brief (every LLM plan's realisation scored against the brief of a "
  "fixed derangement of the prompts, seed 20261203) and a random valid-plan baseline (30 plans per seed sampled from "
  "the R6-166 grammar export, each scored against every prompt). Scoring: R6-007 adherence against the R6-220 "
  "attribute sidecar; the key is the realised KeyEvidence::NotesOnly estimate (tonic, and mode where the prompt states "
  "it), so the score never reads the plan's declared key. Tempo and metre of an LLM plan are whatever it declares, so "
  "they are reported as by_construction checks.",
  "Unit = prompt, n = 30 per provider at seed 2026 (the seed present for every prompt in both providers); seed 7 as "
  "a second description. Descriptive only.",
  "Prompt-level realised-key satisfaction of claude-direct-mgl and of P-hint at seed 2026, intention-to-treat (a cell "
  "without an accepted plan counts as not satisfied), with the discordant counts b and c beside the X8 counts.",
  "Per-protocol version; claude-tools vs P-hint; local-llm and local-llm-tools vs P-hint (ITT and per-protocol, Qwen "
  "paired only with Qwen-seed stand-ins); each LLM arm vs P-text and vs the current-build A0-A3; seed 7; "
  "shuffled-brief: matched minus deranged adherence per plan; random valid-plan baseline: chance-level satisfaction "
  "per attribute; key misses classified (hyphenated accidentals, bare tonics, mode); genre for the stand-ins only "
  "(not estimable for LLM arms: MGL has no genre field).",
  "Descriptive: discordant-pair counts and proportions with Wilson 95% intervals as a description of these units; no "
  "hypothesis test, no family; ITT and per-protocol side by side; no comparison across providers.",
  "Fixed n (the stored cells and the frozen stand-in runs); single pass; no new provider call.", "offline",
  "Not applicable for a re-analysis; counts that differ from X8 are reported with the build difference that explains "
  "them.",
  "C01-R1 and C01-R2 may describe how often the recorded LLM plans and the parser-only route met the stated key on the "
  "tuning prompts, as a re-analysis of the X8 units; no claim status changes.",
  "Reported as the X8 counts re-described on the evidence build.",
  "A count that contradicts X8 is reported with its cause; no claim status changes.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="reanalysis", methods=["wilson_ci"], fallback="descriptive", moves=[])

X(63, "Parser-only route on held-out phrasings: stated attributes vs a deranged-brief null (E57b)",
  "On held-out prompts the parser was never tuned on, does the parser-only route (P-text) carry the key, mode, tempo "
  "and metre the prompt states into the realised notes more often than the attributes of another prompt (a "
  "deranged-brief null)?",
  ["C01-R3", "C01-R4"], ["R6-226"],
  "New units from two sources, reported separately and together: (a) the 10 MG-145 held-out prompts P031..P040 (" +
  HOLDOUT + ", file hash equal to holdout_sha256 in " + PREREG + "); they are committed and visible, so they are new "
  "units but not sealed ones, and no MG-286 cell used them; (b) the 12 R6-004 sealed briefs (authored by a separate "
  "session, unsealed by R6-235 after the R6-230 freeze). Arm: P-text on the evidence build (`studio lab arm`, R6-011; "
  "prompt text only, no hints, so the tempo target is not copied into the arm), three seeds of the 20261203 family per "
  "prompt. Scoring: `studio adherence` (R6-007) against the prompt's own stated attributes (" + HATTR + " for "
  "P031..P040: key tonic, mode where stated, tempo hint with the R6-007 tolerance; the sealed briefs' sidecars: key, "
  "mode, tempo, metre), key from KeyEvidence::NotesOnly; null: the same realisation scored against the attributes of a "
  "fixed derangement of the 22 prompts (seed 20261203, committed before the run). Whether the key-parser fix "
  "(fix/r5-prompt-key-parser, in progress) is in the evidence build is recorded; the tuning prompts are not units of "
  "this entry.",
  "Unit = prompt (mean over 3 seeds), n = 22 paired (matched vs deranged). An exact one-sided Wilcoxon signed-rank "
  "test at n = 22 has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved "
  "n is stated before the run, and a null is reported as 'not distinguished at MDE d'.",
  "Prompt-level stated-attribute satisfaction (share of the prompt's stated attributes met by the realisation), "
  "matched minus deranged, P-text.",
  "Per-attribute coverage (key tonic, mode, tempo, metre) on held-out prompts; held-out vs tuning key coverage of "
  "P-text on the evidence build (Fisher exact, two-sided: the generalisation gap of the parser beyond the phrasings it "
  "was developed on); the two sources separately; key misses classified (hyphenated accidentals, bare tonics, mode "
  "words).",
  "Exact Wilcoxon signed-rank (one-sided, matched above deranged) on paired prompt means, raw p recorded by the runner "
  "and adjusted once in R6-090 within family C01-R3; Hodges-Lehmann shift with percentile bootstrap 95% CI (10,000, "
  "seed 20261203, prompts resampled); Fisher exact and Wilson intervals for the secondaries with Holm within the entry; "
  "pre-named fallback: paired sign test.",
  "Fixed n (22 held-out prompts); single pass after the holdout unseal; no interim looks.", "offline",
  "Matched satisfaction not above deranged satisfaction (Holm-adjusted p >= 0.05 or CI includes 0).",
  "C01-R3 may say that the parser-only step carried the stated attributes into the realised notes on held-out "
  "phrasings, with per-attribute coverage and the generalisation gap to the tuning prompts.",
  "C01-R3 says no transfer of stated attributes was distinguished on held-out phrasings at the stated MDE.",
  "Matched satisfaction at or below the deranged null: C01-R3 is narrowed to the tuning phrasings and the parser's "
  "held-out misses are listed.",
  excl=("Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded and listed in "
        "attempts.jsonl; a sealed file whose hash differs makes that source not_estimable, never repaired; no "
        "exclusion based on a metric value."),
  weight="contrast", family="C01-R3", moves=["C01-R3"],
  methods=["wilcoxon_signed_rank_exact", "hodges_lehmann", "percentile_bootstrap_ci", "fisher_exact", "wilson_ci",
           "holm"],
  fallback="sign_test", support_rule="holm_p < 0.05 and hl_shift(matched - deranged) > 0")

X(58, "Recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance",
  "On the evidence build, which accepted recorded LLM plans realise differently from their recorded midi_sha256 and "
  "for which listed cause, which MGL constructs do the models use, how many repair turns did acceptance take, and how "
  "much of the score variance is prompt versus engine seed?",
  ["C20-R2", "C01-R2", "C06-R1", "C11-R1"], ["R6-222"],
  "Re-analysis of the frozen recorded set X8 already examined (weight reanalysis; descriptive, no family, moves no "
  "claim). " + REC + " Parts: (1) recompile every accepted plan with its cell seed on the evidence build and compare "
  "with the recorded midi_sha256; every mismatch is classified by a cause frozen here before the run: (a) R6-013 "
  "CADENCE realisation (plans with a CADENCE statement; X8 lists `mgl.compile.unrealized` in 38 of 54 and 23 of 55 "
  "Claude plans), (b) R6-015 energy and density fix (plans with ENERGY ramps or density values), (c) export version-1 "
  "re-encoding (X8: 2 of 183 plans equal the recorded hash only after version-1 re-encoding), (d) any other change of "
  "the engine version string recorded by R6-003 between the MG-286 build and the evidence build, named by feature; a "
  "mismatch whose plan uses none of the constructs of (a)-(d) is unexplained (X8 found 183 of 183 identical on the "
  "pinned build); (2) construct use per arm against every production of the R6-166 grammar export (productions never "
  "used are listed); (3) repair funnel per arm from the cells: requests, repair turns, final status, accepted; (4) "
  "each accepted plan re-realised with five extra seeds from the 20261203 family and scored by R6-007 and the R6-005 "
  "report, variance split into between-prompt and within-plan engine-seed parts.",
  "All accepted recorded plans (183 at the X8 count) and all recorded cells for the funnel. Descriptive census of a "
  "frozen set: no inferential test and no interval; counts and proportions are reported.",
  "Count of unexplained mismatches (accepted plans whose evidence-build realisation differs from the recorded "
  "midi_sha256 for no listed cause), beside the mismatch count per listed cause.",
  "Constructs used per arm (plans using / plans) and grammar productions never used; repair-turn funnel per arm; "
  "variance shares (prompt, engine seed) per metric; the LLM-sample component is not_estimable as a separate quantity "
  "(one recorded sample per cell, confounded with the seed) and is shown only as a descriptive residual; Claude and "
  "Qwen tables side by side, never compared.",
  "Descriptive census: counts and proportions per arm and per cause; variance shares as point values; every drift row "
  "listed with its cause and the first differing event; no tests and no intervals.",
  "Full census; no early stop.", "offline",
  "Not applicable for a re-analysis; unexplained mismatches are reported by plan.",
  "C20-R2 may describe that every recorded plan realises identically on the evidence build except for mismatches "
  "explained by named Round 6 features; C01-R2 may cite the construct and funnel counts; no claim status changes.",
  "Not applicable for a census; an incomplete census is reported as incomplete.",
  "Unexplained mismatches are named by plan, and the paper's C20-R2 wording is limited to the plans that realise "
  "identically or differ for a listed cause.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="reanalysis", methods=[], fallback="descriptive", moves=[])

X(59, "Trivial-generator controls for the headline metrics (per provider, one import path)",
  "Does the composite, and does each headline metric, separate real songs from a constant chord, an arpeggio loop and "
  "random notes when every arm enters through the same import path?",
  ["C13-R1", "C13-R2", "C02-R4"], ["R6-223"],
  "Three trivial generators (constant repeated chord, diatonic arpeggio loop, uniform random notes; scripts/r6/"
  "controls/trivial.py, seed 20261203) at the lengths and tempi of the R6-004 songs. Every arm is scored on the same "
  "representation: the references (the R6-004 songs, primary; the re-realised accepted recorded plans of each "
  "provider, secondary) are exported to SMF and re-imported through the same legacy MIDI import as the controls "
  "(src/workspace/legacy_import.cpp), so metrics that read declared structure cannot separate by representation. "
  "Scores from `studio analyze` (R6-069) and the R6-005 report; metric directions from the R6-006 cards. Reference "
  "sets are never pooled: R6-004 songs, Claude plans and Qwen plans are reported separately (" + REC + "). Headline "
  "metrics: the composite (primary) and every metric the paper cites, listed in the entry before the run.",
  "Primary: 24 R6-004 songs vs 72 controls per generator (24 lengths x 3 seeds; 216 controls in total); unit = item; "
  "the recorded-plan secondaries cluster by prompt (30 prompts per provider). With 24 reference and 72 control items "
  "an AUC of 0.8 has a 95% half-width of about 0.1.",
  "Composite AUC separating the R6-004 songs from each trivial generator in the composite's claimed direction; one "
  "p per primary by intersection-union: the primary p is the largest of the three one-sided permutation p values, so "
  "support requires separation from every generator.",
  "Per-metric AUC per generator with intervals for each headline metric (Holm within the entry); the same per "
  "provider on the recorded plans with prompt-cluster bootstrap intervals; metrics that rank a trivial generator "
  "above the reference median (named); registry-wide share for all metrics (descriptive).",
  "One-sided permutation test of AUC = 0.5 per generator for the composite (10,000 permutations, seed 20261203), "
  "intersection-union p = max of the three, raw p recorded by the runner and adjusted once in R6-090 within family "
  "C13-R1; Mann-Whitney AUC with percentile bootstrap 95% CI (items resampled within set; recorded plans resampled by "
  "prompt cluster); secondaries Holm within the entry; pre-named fallback: exact binomial test on above-median counts "
  "per generator, intersection-union.",
  "Fixed n; single pass.", "offline",
  "The composite's AUC against some trivial generator is not above 0.5 (intersection-union Holm-adjusted p >= 0.05).",
  "C13-R1 may say the composite separates real songs from three trivial generators on one representation, with the "
  "AUC values, and name the headline metrics that do and do not separate.",
  "The composite is reported as not distinguished from trivial controls at the stated MDE.",
  "The composite ranks a trivial generator above real songs: it is removed from quality wording in the paper.",
  weight="contrast", family="C13-R1", moves=["C13-R1"],
  methods=["permutation_test", "mann_whitney_auc", "percentile_bootstrap_ci", "cluster_bootstrap_ci", "holm"],
  fallback="exact_binomial", support_rule="holm_p < 0.05 and composite_auc > 0.5 against every trivial generator")

X(60, "X4c stale-base refusal on planted edit cases (documented property)",
  "When the X4 edit-safety result is re-run with planted stale cases, does the workspace refuse every change prepared "
  "against a stale base, conflicting or not, as its design states?",
  ["C07-R1"], ["R6-225"],
  "Planted edit cases frozen in cases.json before the run: 3 classes (control, stale-but-non-conflicting, "
  "stale-conflicting) x 40 cases over 8 workspaces built from the R6-004 songs, class order randomised per workspace "
  "(seed 20261203), run through `studio do` and the R6-067 edit-op commands on the evidence build. The refusal of a "
  "stale base is a design property: src/workspace/service.cpp refuses every change whose base token differs from the "
  "branch head (`ws.service.stale`, 'prepare it again'), so the stale-but-non-conflicting refusal rate is 1.0 by "
  "construction and is reported as that documented property, never as a measured false-refusal rate. Lock and scope "
  "refusals of disjoint proposals are E06's question and are not repeated.",
  "120 planted cases in 8 workspaces (census of the frozen case set). Descriptive census of a frozen set: no "
  "inferential test and no interval; counts and proportions per class are reported.",
  "Refusal rate on stale-but-non-conflicting cases (documented property 1.0; any commit is a deviation from the "
  "design and is reported as a defect).",
  "Refusal rate on stale-conflicting cases (expected 1.0) and commit rate on control cases (expected 1.0); refusal "
  "codes per class; counts per workspace.",
  "Descriptive census: counts and proportions per class and workspace; no tests and no intervals.",
  "Fixed n; single pass.", "offline",
  "A stale case commits, or a control case is refused.",
  "C07-R1 may state, as a documented and verified design property, that every stale-base change is refused, "
  "including disjoint ones, and that the person must prepare it again.",
  "Not applicable (by_construction).",
  "A stale case commits: C07-R1 is corrected and a defect is filed.",
  weight="by_construction", methods=[], fallback="descriptive", moves=[])

X(64, "X6b metric null control and graded perturbations on varied material",
  "Do registry metrics stay unchanged under a re-serialisation that changes no musical content, and do the metrics "
  "expected to move respond to graded perturbations of new, varied material?",
  ["C13-R1", "C13-R4"], ["R6-228"],
  "The 24 R6-004 songs (new material, not the fallback preset X6 used). Null control: re-serialise only (export and "
  "re-import without edits); no registry metric may move. Graded perturbations: three strengths of note displacement, "
  "transposition of single voices and rhythmic jitter, with the metrics expected to move listed per perturbation "
  "before the run. Scores from `studio analyze` (R6-069) and the R6-005 report on the evidence build.",
  "24 songs x (1 null + 3 perturbations x 3 strengths). " + CHECK,
  "Count of registry metrics whose value moves under the null control on any song (invariant: 0).",
  "Per expected metric: share of songs with monotone response across the three strengths, and Spearman rank "
  "correlation between strength and change (descriptive); metrics that move without being expected (named).",
  "Descriptive census: counts per metric and perturbation; Spearman values as descriptions; no tests and no intervals.",
  "Fixed n; single pass.", "offline",
  "Any metric moves under the null control.",
  "C13-R1 may cite a passed null control and the graded responses on varied material as checks.",
  "Not applicable (check).",
  "Metrics that move under the null control are named and marked invalid until fixed.",
  weight="check", methods=["spearman"], fallback="descriptive", moves=[],
  support_rule="metrics_moved_under_null == 0")

X(65, "X2c adherence over the non-default genre presets",
  "Does each non-default genre preset realise the R6-004 briefs re-targeted to it without silently falling back to "
  "another preset, and what is the stated-attribute adherence per preset?",
  ["C02-R4", "C01-R1"], ["R6-229"],
  "For each of the 23 non-default genre presets of the evidence build, the 24 R6-004 briefs re-targeted to that "
  "preset (genre field replaced, all other targets kept) are realised offline with one seed of the 20261203 family and "
  "scored with `studio adherence` (R6-007); the preset actually used is read from the realisation record.",
  "23 presets x 24 briefs (census of a frozen set). " + CHECK,
  "Count of realisations that silently used a preset other than the requested one (invariant: 0).",
  "Stated-attribute adherence pass rate per preset (descriptive); announced fallbacks per preset; presets whose pass "
  "rate is below the default preset's (named).",
  "Descriptive census: counts and proportions per preset; no tests and no intervals.",
  "Fixed n; single pass.", "offline",
  "Any silent fallback to another preset.",
  "C02 may cite per-preset adherence beyond the fallback preset, as a check on a frozen set.",
  "Not applicable (check).",
  "Silent fallbacks are named and filed as defects; the paper's genre wording is limited to presets that pass.",
  weight="check", methods=[], fallback="descriptive", moves=[], support_rule="silent_fallbacks == 0")

X(66, "X5 roundtrip rerun after the lossless decompile fix",
  "After R6-224, do compile-decompile-compile and MIDI export with re-import keep every note event and the tempo and "
  "metre maps on the R6-004 songs and the recorded plans?",
  ["C08-R1", "C08-R2"], ["R6-236"],
  "On the evidence build (which includes R6-224): compile, decompile, compile; and MIDI export with re-import (note "
  "events, tempo map, metre map) for the 24 R6-004 songs and the accepted recorded plans (" + REC + "), with the 2 "
  "plans that lost 8 notes in X8 listed first.",
  "24 songs plus all accepted recorded plans (census). " + CHECK,
  "Count of items with a lost or added note event or a tempo or metre map difference after the roundtrip (invariant: "
  "0).",
  "Per-path counts (decompile path, export path); onsets and pitches compared separately from durations and metre "
  "(C08-R2); the two X8 overlap plans by name.",
  "Descriptive census: counts per item and path; no tests and no intervals.",
  "Full census; no early stop.", "offline",
  "Any lost or added note event, or any tempo or metre map difference.",
  "C08-R1 may say the roundtrip keeps every note event and both maps on the tested set after the fix.",
  "Not applicable (check).",
  "Differences are listed by item and path; C08-R1 is narrowed to the paths that pass.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="check", methods=[], fallback="descriptive", moves=[],
  support_rule="lost_or_added_note_events == 0 and map_differences == 0")

X(61, "Operator-authored plans vs direct note lists (optional)",
  "Optional: for the 30 tuning prompts, do MGL plans written by a Claude desktop operator session meet the stated "
  "attributes more often than direct note lists written by the same session?",
  ["C01-R1", "C01-R2"], ["R6-227"],
  "Optional and non-blocking, and the only Round 6 entry that needs new model output: it runs only if a desktop "
  "operator session (outside the autonomous pass) writes the files; never a predecessor of the pack or the round, and "
  "an outcome of not_run blocks nothing (exempt from the P6 not_run rule). One operator session (model id and date "
  "recorded) following the R6-181 guide writes, per prompt, one MGL plan and one direct note list in a counterbalanced "
  "order, without access to the attribute sidecar or the scoring; plans are realised with `studio reproduce` (R6-009), "
  "note lists rendered to SMF and imported; both are scored afterwards by the R6-002 runner in a different session "
  "with R6-007 against the R6-220 attribute sidecar. Never pooled with the recorded API arms; no API spend.",
  "Unit = prompt, n = 30 paired; precision only, MDE stated before the run.",
  "Prompt-level stated-attribute satisfaction, plan minus note list (descriptive paired difference).",
  "Per-attribute satisfaction; registry metric values on both forms (descriptive); editing effort (statements vs notes written).",
  "Paired differences with percentile bootstrap 95% CI (10,000, seed 20261203); descriptive only and outside every "
  "claim family, since an optional entry that is not run must not enter a family.",
  "Fixed n; single pass; may be not_run.", "offline",
  "Plans not above note lists on stated attributes (CI includes 0).",
  "C01 may cite an operator-authored contrast as an illustration, labelled with the model id and date; no claim "
  "status changes.",
  "Reported as no difference distinguished at the stated MDE.",
  "Note lists meet the attributes more often: stated as a limitation of C01-R1.",
  weight="contrast", methods=["percentile_bootstrap_ci"], fallback="descriptive", moves=[])
