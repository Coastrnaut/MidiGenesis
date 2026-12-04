"""Round 6 design block A10: recorded LLM plans (phase AD, theme T31).

Lead decision D3 (2026-12-03): every Round 6 statement about LLM-written plans is measured on data that already exist,
read through one recorded-plan corpus loader (R6-220), with no provider call. Feature ids R6-198 (moved here from
phase G with its entry E56), R6-220..R6-227; experiments E56..E61. M-numbers refer to the D3 list:
M1 LLM plan vs parser-only arms (E57, with the M4 shuffled-brief null and the M5 random valid-plan baseline as
secondaries), M2 constructs, M3 seed variance, M6 repair funnel and M10 recompile census (E58), M7 and M11
paper-concession reruns (E60, with the decompiler fix R6-224), M8 trivial-generator controls (E59), M9 independent
fixtures (folded into R6-004 as a sealed holdout set), M12 operator-authored arm (E61, optional, never blocking).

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
- Prompts: docs/lab/engineering/benchmarks/round2-comparative-tuning.json (30 prompts P001..P030 with text and genre and tempo hints).
Prior exploratory result (docs/lab/paper/exp/x8-results.md, RP-164, pinned build): all 183 accepted plans validate,
compile and rerun byte-identically and equal the recorded midi_sha256 (0 drift); 181 of 183 roundtrip identically (2
local-llm-tools plans lose 8 notes to `mgl.decompile.overlap`, src/mgl/decompiler.cpp); the parser-only stand-ins
P-text and P-hint met the stated key in 20 of 30 prompts at seed 2026 (misses: hyphenated accidentals and bare tonics);
MGL has no genre field. The E57 hypothesis was formed from X8, so E57 is a registered re-measurement on the Round 6
build with a non-circular key check, not a blind confirmation, and says so.
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X

PH.update({"AD": "Round 6 recorded LLM plans"})
THEMES.update({"T31": "Recorded LLM plans"})

MG286 = ".autonomy/evidence/MG-286/"
CL = MG286 + "real-claude-20261201T2103Z/"
QW = MG286 + "real-qwen-ctx66048-20261202T0220Z/"
PROMPTS = "docs/lab/engineering/benchmarks/round2-comparative-tuning.json"
LOADER = "scripts/r6/corpus/loader.py"
ATTR = "scripts/r6/corpus/prompt_attributes.json"
X8 = "docs/lab/paper/exp/x8-results.md"
REC = ("Recorded data only, read through the R6-220 corpus loader (" + LOADER + ") with every plan file checked against "
       "its cell's mgl_sha256; zero provider calls and zero outbound connections; recorded model ids and dates are "
       "data, not a new sample. Claude and Qwen cells are paired only within provider and never pooled or contrasted "
       "with each other.")
REC_SEEDS = ("Recorded seeds as stored in cells.jsonl (Claude 2026 and 7; Qwen 2026, 7 and 99); new engine seeds from "
             "the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version and "
             "flags (R6-003); evidence files pinned by sha256; entry hash checked by the R6-002 runner.")
REC_EXCL = ("Failed cells are never excluded: intention-to-treat scores them as failures. Only a plan file whose sha256 "
            "differs from its cell is excluded, each listed in attempts.jsonl; no exclusion based on a metric value.")
RUNNER = ("Experiment via the R6-002 runner (`python -I scripts/r6/run_experiment.py E{n}`), which checks the frozen "
          "entry hash, reads recorded data only through the R6-220 loader, calls only `midigenesis_ws studio` commands "
          "(R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file "
          "with its outcome. No product source change in this feature, so mg_core stays Qt-free and nothing new links "
          "Qt. Test approach: the research ctest runs the entry on a three-prompt fixture copied from the cell schema "
          "(one failed cell, one hash-mismatched plan) and checks the manifest fields, the result schema and the "
          "outcome word before the registered run.")

# ---------------------------------------------------------------- theme
th("T31", "C01-R1, C01-R2, C02-R4, C05-R1, C06-R1, C11-R1, C12-R1, C13-R1, C07-R1, C08-R1",
   "The paper's statements about LLM-written plans can be measured on the plans the models actually wrote in MG-286 "
   "and MG-642, at zero cost: an LLM plan realised by the offline engines meets the prompt's stated attributes more "
   "often than the parser-only route on the same prompts (E57), plans keep their meaning across builds (E58), the "
   "headline metrics separate real songs from trivial generators (E59), and the concessions of the paper audit are "
   "re-measured with their missing controls (E60).",
   "The LLM-plan arm is not above the parser-only stand-in on realised key adherence (E57); scores do not drop when a "
   "plan is scored against another prompt's brief (E57 shuffled-brief null); any recorded plan realises differently "
   "on the Round 6 build (E58); headline metrics cannot separate trivial generators from real songs (E59).",
   "Parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (R6-011); grammar-sampled random valid "
   "plans; a derangement of prompts as a shuffled-brief null; constant, arpeggio and random-note generators.",
   OFF,
   "Round 5 recorded 183 accepted LLM plans, but the paper's model statements rest on outcome scores O1-O5 whose "
   "attribute adherence cannot be recomputed for A0-A3, and the X8 exploratory pass showed what can be measured on the "
   "plans themselves.",
   "Support: C01 and C05 may cite a recorded-plan adherence difference, observational, per provider, for the recorded "
   "model ids and the MG-286 prompt kit only. Null: no difference distinguished at the stated MDE. Contrary: the "
   "parser-only route matches or beats LLM plans on stated attributes, and C01-R2 is narrowed to validity and "
   "editability.")

# ---------------------------------------------------------------- AD features
F(220, "Recorded-plan corpus loader and source census", "AD", [R + "001"], "T31", "build", "offline",
  ["C12-R1", "C11-R1", "C05-R1"], [],
  [LOADER, "scripts/r6/corpus/sources.json", ATTR, "tests/r6/corpus/", "docs/lab/round6/results/corpus-census.json"],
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
  "prompt text and hints before any Round 6 scoring and pinned by sha256",
  ["governance.r6_corpus_loader", "governance.r6_corpus_census"],
  "The census equals the X8 counts (183 accepted plans: 54, 55, 46 and 28 per LLM arm; 0 hash mismatches); every "
  "record is yielded once; a planted duplicate, a planted hash mismatch and a planted unknown source are handled as "
  "specified; the attribute sidecar states key for 30 prompts and metre for 2 (P021 6/8, P028 7/8)",
  ["docs/lab/round6/results/corpus-census.json", ATTR],
  "Behaviour: every Round 6 entry sees one verified, deduplicated recorded set and one frozen attribute table.",
  "Any entry opens an evidence file directly, or the census differs from the files on disk.",
  "Committed MG-286, MG-375, MG-201 and MG-642 evidence (read-only); " + PROMPTS + ".",
  [("Why one loader?", "So E02, E13, E29, E44, E56-E61 and the critique entries count the same records; a governance "
    "test fails if any scripts/r6 file other than the loader opens a path under .autonomy/evidence/."),
   ("Attributes from the LLM's own plan?", "No: attributes come from the prompt text and hints only, by a written "
    "rule, so the score cannot read the plan being scored."),
   ("A4 cells?", "Kept as records; they share mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, "
    "which the census states.")],
  "Python stdlib only under scripts/r6/corpus/ with `python -I`; no C++ or CMake, so the Qt-free core is untouched. "
  "Tests run the loader on a fixture tree copied from the cell and wire schemas and on the committed evidence, and "
  "compare the census with the X8 counts in " + X8 + ".")

F(198, "E56 observational re-analysis of the MG-286 recorded arms", "AD",
  [R + "002", R + "007", R + "009", R + "011", R + "061", R + "220"], "T31", "experiment", "offline",
  ["C05-R1", "C01-R2", "C02-R4", "C11-R1"], ["E56"],
  ["tests/r6/e56/", "docs/lab/round6/results/E-56/"],
  "Run E56 on the recorded MG-286 cells read through the R6-220 loader, with no provider call: re-realise every "
  "accepted plan with its cell seed on the pinned build (`studio reproduce`, R6-009), score the realisation with "
  "`studio adherence` (R6-007, realised key from KeyEvidence::NotesOnly) against the prompt's stated attributes from "
  "the R6-220 sidecar, re-derive the A4 refined scores offline with `studio lab` (R6-011), and compare the recorded "
  "arms paired by prompt within provider",
  ["research.r6_e56"],
  "Registered analysis ran on the stored cells with zero provider calls; integrity table and result recorded with "
  "manifest and the stated limits",
  ["docs/lab/round6/results/E-56/result.md", "docs/lab/round6/results/E-56/manifest.json",
   "docs/lab/round6/results/E-56/integrity.json"],
  "See E56.", "See E56 null rule.",
  "Recorded MG-286 cells and plans via the R6-220 loader; " + PROMPTS + " and the R6-220 attribute sidecar.",
  [("Failed cells?", "Kept: intention-to-treat scores them 0; per-protocol (accepted plans only) is reported "
    "separately."),
   ("Claude vs Qwen?", "Descriptive only: different runs, dates, budgets and configurations; no test across "
    "providers."),
   ("Unequal seeds?", "Unit = prompt (mean over the seeds present); seed counts per prompt are reported.")],
  RUNNER.format(n=56))

F(221, "E57 LLM plan vs parser-only route on stated attributes, with shuffled-brief and random-plan controls", "AD",
  [R + "002", R + "007", R + "009", R + "011", R + "061", R + "166", R + "220"], "T31", "experiment", "offline",
  ["C01-R1", "C01-R2", "C02-R4", "C13-R1"], ["E57"],
  ["tests/r6/e57/", "scripts/r6/corpus/random_plans.py", "docs/lab/round6/results/E-57/"],
  "Run E57: the accepted recorded plans of each LLM arm re-realised with their cell seeds (`studio reproduce`, "
  "R6-009) against the parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (`studio lab arm`, "
  "R6-011) on the same 30 prompts and seeds, all scored by `studio adherence` (R6-007, KeyEvidence::NotesOnly) "
  "against the R6-220 attribute sidecar; plus a shuffled-brief null (every plan scored against a fixed derangement of "
  "the prompts) and a random valid-plan baseline (plans sampled from the R6-166 grammar export by a stdlib sampler, "
  "kept when `studio reproduce` compiles them without error)",
  ["research.r6_e57"],
  "Registered analysis ran; ITT and per-protocol results recorded separately per provider with manifest",
  ["docs/lab/round6/results/E-57/result.md", "docs/lab/round6/results/E-57/manifest.json",
   "docs/lab/round6/results/E-57/derangement.json"],
  "See E57.", "See E57 null rule.",
  "Recorded MG-286 plans via the R6-220 loader; the attribute sidecar; 30 random valid plans per seed from the "
  "R6-166 grammar (sampler seed 20261203).",
  [("Recorded A0-A3 outputs?", "Not estimable on stated attributes (only O1-O5 and a MIDI hash were kept); A0-A3 "
    "are re-run on the current build through R6-011 and labelled current-build engines, never the recorded arms."),
   ("Was the hypothesis seen before?", "Yes: X8 (RP-164) reported plan-level counts on the same plans; the result "
    "says so, and the primary uses the realised notes-only key, which X8 did not."),
   ("Genre?", "Not estimable for LLM arms (MGL has no genre field); reported for the stand-ins only."),
   ("Derangement fixed?", "Yes: one derangement drawn with seed 20261203 and committed before the run.")],
  RUNNER.format(n=57) + " The random-plan sampler is a stdlib script that expands the R6-166 grammar JSON with a "
  "fixed seed; its output files and sha256 values are written before scoring.")

F(222, "E58 recorded-plan census: recompile identity, constructs, repair funnel and seed variance", "AD",
  [R + "002", R + "005", R + "007", R + "009", R + "061", R + "166", R + "220"], "T31", "experiment", "offline",
  ["C20-R2", "C01-R2", "C06-R1", "C11-R1"], ["E58"],
  ["tests/r6/e58/", "docs/lab/round6/results/E-58/"],
  "Run E58 on all accepted recorded plans: recompile each on the Round 6 build and compare with the recorded "
  "midi_sha256 (drift census); count the MGL constructs each arm uses against the productions of the R6-166 grammar "
  "export; tabulate the repair funnel per arm (requests, repair turns, final status) from the cells; and re-realise "
  "each plan with five extra engine seeds to split metric and adherence variance into prompt and engine-seed parts",
  ["research.r6_e58"], "Registered census ran; counts recorded with manifest",
  ["docs/lab/round6/results/E-58/result.md", "docs/lab/round6/results/E-58/constructs.json",
   "docs/lab/round6/results/E-58/funnel.json"],
  "See E58.", "See E58 null rule.", "All accepted recorded plans via the R6-220 loader; R6-166 grammar export.",
  [("Drift found?", "Reported per plan with the first differing event; it is the result, never an exclusion."),
   ("LLM-sample variance?", "One recorded sample per cell: the two Claude cells per prompt differ in both sample and "
    "seed, so the LLM-sample component is reported only as a descriptive residual and marked not_estimable as a "
    "separate quantity."),
   ("Construct parser?", "Statement keywords from the R6-166 grammar export, not a hand list.")],
  RUNNER.format(n=58))

F(223, "E59 trivial-generator controls for the headline metrics", "AD",
  [R + "002", R + "004", R + "005", R + "061", R + "069", R + "220"], "T31", "experiment", "offline",
  ["C13-R1", "C13-R2", "C02-R4"], ["E59"],
  ["tests/r6/e59/", "scripts/r6/controls/trivial.py", "docs/lab/round6/results/E-59/"],
  "Run E59: a stdlib script writes three trivial generators as SMF (a constant repeated chord, a diatonic arpeggio "
  "loop and uniform random notes, each at the R6-004 songs' lengths and tempi), imports each into a fresh workspace "
  "with the existing legacy MIDI import (src/workspace/legacy_import.cpp) and scores them with `studio analyze` "
  "(R6-069) and the R6-005 metric report beside the R6-004 songs and the re-realised recorded plans",
  ["research.r6_e59"], "Registered analysis ran; per-metric separation recorded with manifest",
  ["docs/lab/round6/results/E-59/result.md", "docs/lab/round6/results/E-59/per-metric.json"],
  "See E59.", "See E59 null rule.",
  FIX + "; recorded plans via the R6-220 loader; trivial controls from scripts/r6/controls/trivial.py (seed 20261203).",
  [("Why trivial generators?", "A metric that ranks a constant chord or random notes like a song carries no "
    "information about songs; this is the known-bad control the paper audit asked for."),
   ("Which metrics are headline?", "The composite and every metric the paper cites, listed in the entry before the "
    "run.")],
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

F(225, "E60 paper-concession reruns: edit refusals, metric null and graded controls, genres and roundtrip", "AD",
  [R + "002", R + "004", R + "005", R + "007", R + "009", R + "061", R + "067", R + "069", R + "220", R + "224"],
  "T31", "experiment", "offline", ["C07-R1", "C08-R1", "C13-R1", "C02-R4"], ["E60"],
  ["tests/r6/e60/", "docs/lab/round6/results/E-60/"],
  "Run E60, the reruns the paper audit (docs/lab/paper/adversarial-review.md) asked for: X4 edit safety with "
  "stale-but-non-conflicting edits (false refusals), randomised class order and planted cases defined before the run "
  "(`studio do` and the R6-067 edit-op and lock commands); X6 metric validity with a null control (re-serialise only) "
  "and graded perturbations on varied material (recorded plans, not the fallback preset); X2 adherence over the 23 "
  "non-default genre presets; and X5 roundtrip after the R6-224 fix including MIDI export and re-import with tempo "
  "and metre maps",
  ["research.r6_e60"], "Registered analysis ran; result recorded with manifest",
  ["docs/lab/round6/results/E-60/result.md", "docs/lab/round6/results/E-60/cases.json"],
  "See E60.", "See E60 null rule.",
  FIX + "; recorded plans via the R6-220 loader; planted edit cases frozen in cases.json before the run.",
  [("Why one entry?", "Each part answers one audit finding about an X1-X7 result; one entry keeps them in one frozen "
    "file with one primary and Holm across the rest."),
   ("Same fixtures as the paper?", "No: new planted cases and varied material, so the reruns do not inherit the "
    "fallback-genre concentration the audit found.")],
  RUNNER.format(n=60))

F(227, "E61 operator-authored plans vs direct note lists (optional)", "AD",
  [R + "002", R + "007", R + "009", R + "061", R + "181", R + "220"], "T31", "experiment", "offline",
  ["C01-R1", "C01-R2"], ["E61"],
  ["tests/r6/e61/", "docs/lab/round6/results/E-61/"],
  "Optional and non-blocking: a Claude desktop operator session following the R6-181 guide writes, for each of the 30 "
  "tuning prompts, one MGL plan and one direct note list (JSON notes rendered to SMF by a stdlib script and imported "
  "with the legacy MIDI import); both are scored with `studio adherence` (R6-007) against the R6-220 attribute "
  "sidecar. Labelled with the session's model id and date, never pooled with the recorded API arms; no API spend. The "
  "outcome may be not_run without blocking any feature, the pack or the round",
  ["research.r6_e61"], "Ran or recorded as not_run with its reason; never a predecessor of the evidence pack or the round integration",
  ["docs/lab/round6/results/E-61/result.md"],
  "See E61.", "See E61 null rule.", "30 tuning prompts and the R6-220 attribute sidecar; operator-written files.",
  [("Why optional?", "It needs an operator session; nothing in the Round 6 pass depends on it."),
   ("Pooled with API arms?", "Never; it is a separate, labelled arm.")],
  RUNNER.format(n=61), optional=True)

# ---------------------------------------------------------------- AD experiments
X(56, "Observational re-analysis of the MG-286 recorded arms (P001..P030)",
  "On the 30 MG-286 prompts, how do the recorded Claude arms (direct MGL, MGL with two read-only tools, A4 = direct "
  "plan plus the offline MG-281 refinement) and the recorded Qwen arms (direct MGL, MGL with tools) compare on the "
  "stated-attribute adherence of their re-realised accepted plans?",
  ["C05-R1", "C01-R2", "C02-R4", "C11-R1"], ["R6-198"],
  "Observational, recorded data only. " + REC + " An accepted plan is a cell with `status == ok` and a non-empty "
  "mgl_sha256 (the cells' `accepted` field counts refinement proposals and is never used). Each accepted plan is "
  "re-realised with its cell seed on the pinned build (R6-009) and scored by R6-007 (KeyEvidence::NotesOnly) against "
  "the R6-220 attribute sidecar. A4 shares its mgl_sha256 with the claude-direct-mgl cell of the same prompt and seed, "
  "so plan-level A4 adherence equals direct by construction; the A4 contrast uses the score-level fields of the "
  "refined score re-derived with R6-011. Comparisons within provider: claude-tools vs claude-direct-mgl (primary), "
  "A4 vs claude-direct-mgl, local-llm-tools vs local-llm.",
  "Unit = prompt (mean over the seeds present), n = 30 paired within provider; with n = 30 an exact Wilcoxon "
  "signed-rank has about 0.8 power near a standardised paired effect of 0.55 at alpha 0.05; the MDE at the achieved n "
  "is reported. Limits: one model version per provider, one date each, one prompt kit, uneven Qwen seeds.",
  "Prompt-level R6-007 adherence pass rate, claude-tools minus claude-direct-mgl, intention-to-treat (a cell without "
  "an accepted plan scores 0).",
  "The same contrast per-protocol (accepted plans only, prompts with an accepted plan in both arms); accepted-plan "
  "rate per arm; A4 vs claude-direct-mgl on score-level fields; local-llm-tools vs local-llm (ITT and per-protocol); "
  "integrity census (mgl_sha256 matches); Claude and Qwen descriptive tables, never contrasted.",
  "Exact Wilcoxon signed-rank on paired prompt means with Hodges-Lehmann shift and percentile bootstrap 95% CI "
  "(10,000, seed 20261203, prompts resampled); Holm across the secondary contrasts within the entry; claim-level Holm "
  "in family C05; no test across providers; pre-named fallback: paired sign test.",
  "Fixed n (the stored cells); single pass; no new calls.", "offline",
  "claude-tools not higher than claude-direct-mgl on the ITT primary (Holm-adjusted p >= 0.05 or CI includes 0).",
  "C05-R1 may cite a recorded-arm adherence difference for tools vs direct MGL, observational, for claude-opus-5-5 "
  "with the MG-286 prompt kit only (n = 30 prompts).",
  "C05-R1 says the recorded tool arm did not differ from direct MGL at n = 30 prompts (MDE stated), for that model "
  "and prompt kit only.",
  "Direct MGL scores higher than tools: C05-R1 says tool observations did not help in the recorded runs.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="contrast", family="C05")

X(57, "LLM plan plus engines vs the parser-only route on stated attributes, with shuffled-brief and random-plan controls",
  "On the same 30 prompts and seeds, does a recorded LLM-written MGL plan realised by the offline engines meet the "
  "prompt's stated key more often than the parser-only route on the current build, and does its adherence drop when "
  "it is scored against another prompt's brief?",
  ["C01-R1", "C01-R2", "C02-R4", "C13-R1"], ["R6-221"],
  "Observational, recorded data only for the LLM arms. " + REC + " Arms per provider: the LLM arms (claude-direct-mgl, "
  "claude-tools; local-llm, local-llm-tools), each accepted plan re-realised with its cell seed (R6-009). Parser-only "
  "stand-ins on the current build (R6-011): P-text (the prompt text alone) and P-hint (adds the tempo hint and, when "
  "the genre hint names a preset, the preset), as in X8 (" + X8 + "); and A0-A3 re-run through bench::generateArm as "
  "current-build engines, never as the recorded arms (the recorded A0-A3 cells kept only O1-O5 and a MIDI hash, so "
  "their stated-attribute adherence is not estimable). Controls: shuffled-brief null (every LLM plan's realisation "
  "scored against the brief of a fixed derangement of the prompts, seed 20261203) and a random valid-plan baseline "
  "(30 plans per seed sampled from the R6-166 grammar export, each scored against every prompt). Scoring: R6-007 "
  "adherence against the R6-220 attribute sidecar; the key is the realised KeyEvidence::NotesOnly estimate (tonic, and "
  "mode where the prompt states it), so the score never reads the plan's declared key. Tempo and metre of an LLM plan "
  "are whatever it declares, so they are reported as checks (by construction), not as support. The hypothesis was "
  "formed from the X8 exploratory pass on the same plans (P-text and P-hint met the key in 20 of 30 prompts at seed "
  "2026); this entry re-measures it with a non-circular key check and says so.",
  "Unit = prompt, n = 30 paired within provider at seed 2026 (the seed present for every prompt in both providers); "
  "seed 7 is a replication secondary. Exact McNemar on 30 pairs detects a discordance split of about 10 to 1 at "
  "alpha 0.05 with 0.8 power when about 11 pairs are discordant; the MDE at the achieved discordance is reported.",
  "Prompt-level realised-key satisfaction, claude-direct-mgl vs P-hint, seed 2026, intention-to-treat (a cell without "
  "an accepted plan counts as not satisfied).",
  "Per-protocol version of the primary (accepted plans only); claude-tools vs P-hint; local-llm and local-llm-tools vs "
  "P-hint (ITT and per-protocol, Qwen paired only with Qwen-seed stand-ins); each LLM arm vs P-text and vs the "
  "current-build A0-A3; seed 7 replication; shuffled-brief null: matched minus deranged adherence per plan (must be "
  "above 0); random valid-plan baseline: chance-level satisfaction per attribute; key misses classified (hyphenated "
  "accidentals, bare tonics, mode); genre for the stand-ins only (not estimable for LLM arms: MGL has no genre field).",
  "Exact McNemar on paired prompt outcomes (fallback: exact binomial test on discordant pairs); Wilcoxon signed-rank "
  "for the shuffled-brief contrast; Holm across secondaries within the entry; claim-level Holm in family C01; ITT and "
  "per-protocol reported side by side; no test across providers.",
  "Fixed n (the stored cells and the frozen stand-in runs); single pass; no new provider call.", "offline",
  "claude-direct-mgl not above P-hint on the ITT primary (Holm-adjusted p >= 0.05), or matched adherence not above "
  "deranged adherence.",
  "C01-R1 and C01-R2 may say that recorded LLM plans realised by the engines met the stated key more often than the "
  "parser-only route on the same prompts, observational, per provider, for the recorded model ids and prompt kit "
  "only; the shuffled-brief drop shows the score responds to the brief.",
  "C01 says no difference was distinguished at the stated MDE; the LLM route is described as valid and editable, not "
  "as more adherent.",
  "The parser-only route meets the key as often or more often: C01-R1 drops the adherence argument for LLM plans.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="contrast", family="C01")

X(58, "Recorded-plan census: recompile identity, constructs, repair funnel and seed variance",
  "Do all accepted recorded LLM plans realise identically on the Round 6 build, which MGL constructs do the models "
  "use, how many repair turns did acceptance take, and how much of the score variance is prompt versus engine seed?",
  ["C20-R2", "C01-R2", "C06-R1", "C11-R1"], ["R6-222"],
  "Census of the frozen recorded set. " + REC + " Parts: (1) recompile every accepted plan with its cell seed and "
  "compare with the recorded midi_sha256 (X8 found 183 of 183 identical on the pinned build; this repeats it on the "
  "Round 6 build); (2) construct use per arm against every production of the R6-166 grammar export (productions never "
  "used are listed); (3) repair funnel per arm from the cells: requests, repair turns, final status, accepted; (4) each "
  "accepted plan re-realised with five extra seeds from the 20261203 family and scored by R6-007 and the R6-005 "
  "report, variance split into between-prompt and within-plan engine-seed parts.",
  "All accepted recorded plans (183 at the X8 count) and all recorded cells for the funnel. Descriptive census of a "
  "frozen set: no inferential test and no interval; any single mismatch falsifies; counts and proportions are "
  "reported.",
  "Count of accepted plans whose Round 6 realisation equals the recorded midi_sha256.",
  "Constructs used per arm (plans using / plans) and grammar productions never used; repair-turn funnel per arm; "
  "variance shares (prompt, engine seed) per metric; the LLM-sample component is not_estimable as a separate quantity "
  "(one recorded sample per cell, confounded with the seed) and is shown only as a descriptive residual; Claude and "
  "Qwen tables side by side, never contrasted.",
  "Descriptive census: counts and proportions per arm; variance shares as point values; every drift row listed with "
  "the first differing event; no tests and no intervals.",
  "Full census; no early stop.", "offline",
  "Any accepted plan whose Round 6 realisation differs from the recorded midi_sha256.",
  "C20-R2 may say every recorded LLM plan realises identically across the MG-286 and Round 6 builds; C01-R2 may cite "
  "the construct and funnel counts.",
  "Not applicable for a census; an incomplete census is reported as incomplete.",
  "Drifting plans are named; C20-R2 narrows to the plans that realise identically.",
  excl=REC_EXCL, seeds=REC_SEEDS, weight="census")

X(59, "Trivial-generator controls for the headline metrics",
  "Do the headline metrics separate real songs from a constant chord, an arpeggio loop and random notes?",
  ["C13-R1", "C13-R2", "C02-R4"], ["R6-223"],
  "Three trivial generators (constant repeated chord, diatonic arpeggio loop, uniform random notes; scripts/r6/"
  "controls/trivial.py, seed 20261203) at the lengths and tempi of the R6-004 songs, imported with the legacy MIDI "
  "import and scored with `studio analyze` (R6-069) and the R6-005 report; reference set: the R6-004 songs and the "
  "re-realised accepted recorded plans (" + REC + "). Headline metrics: the composite and every metric the paper "
  "cites, listed in the entry before the run.",
  "24 R6-004 songs plus 183 recorded plans vs 3 generators x 24 lengths x 3 seeds (216 controls); unit = item. With "
  "207 reference and 72 control items per generator an AUC of 0.7 has a 95% half-width of about 0.07.",
  "Share of headline metrics whose AUC separating each trivial generator from the reference set has a 95% lower "
  "bound above 0.5 in the direction the metric claims.",
  "Per-metric AUC per generator with intervals; metrics that rank a trivial generator above the reference median "
  "(named); composite rank of each generator; registry-wide share for all metrics (descriptive).",
  "Mann-Whitney AUC with percentile bootstrap 95% CI (10,000, seed 20261203, items resampled within set); one-sided "
  "permutation test of AUC = 0.5 per headline metric and generator; Holm across the headline metrics within the entry; "
  "claim-level Holm in family C13; pre-named fallback: exact binomial test on above-median counts.",
  "Fixed n; single pass.", "offline",
  "Any headline metric whose AUC lower bound is not above 0.5 for some trivial generator.",
  "C13 may say each headline metric separates real songs from trivial generators, with the AUC values.",
  "Metrics that do not separate are named and marked uninformative against that control.",
  "A headline metric ranks a trivial generator above real songs: it is removed from quality wording in the paper.",
  weight="contrast", family="C13")

X(60, "Paper-concession reruns: edit refusals, metric null and graded controls, genres and roundtrip",
  "When the X2, X4, X5 and X6 results of the paper are re-run with the controls the audit found missing, do they hold?",
  ["C07-R1", "C08-R1", "C13-R1", "C02-R4"], ["R6-225"],
  "Four parts, frozen in one entry. (a) X4c edit safety (primary): planted edit cases frozen in cases.json before the "
  "run, 4 classes (control, stale-but-non-conflicting, stale-conflicting, locked) x 40 cases over 8 workspaces, class "
  "order randomised per workspace (seed 20261203), run through `studio do` and the R6-067 edit-op and lock commands; "
  "(b) X6b metric validity on varied material (re-realised recorded plans, " + REC + "): a null control "
  "(re-serialise only; no metric may move) and three graded perturbation strengths, with the metrics expected to move "
  "listed before the run; (c) X2c adherence (R6-007) over the 23 non-default genre presets; (d) X5 roundtrip after the "
  "R6-224 fix: compile, decompile, compile and MIDI export, re-import with note events and tempo and metre maps, on "
  "the recorded plans and the R6-004 songs.",
  "Part (a): 160 planted cases, unit = case clustered by workspace; with 40 stale-but-non-conflicting cases a false "
  "refusal rate of 0.1 has a cluster-bootstrap half-width of about 0.1. Parts (b)-(d) as stated in the entry; "
  "deterministic parts report counts.",
  "False-refusal rate on stale-but-non-conflicting edits (refused although the edit touches no changed note).",
  "Refusal rate on stale-conflicting and locked cases; X6b null: count of metrics that move under re-serialisation "
  "(must be 0); graded dose-response per expected metric; X2c adherence per genre preset; X5 roundtrip counts of lost "
  "or added note events and tempo or metre map differences after the R6-224 fix.",
  "Cluster bootstrap 95% CI by workspace for rates; one-sided exact binomial test of the false-refusal rate against "
  "0.1; Spearman trend across strengths for (b); counts for (c) and (d); Holm across secondaries within the entry; "
  "claim-level Holm in family C07; pre-named fallback for (a): cluster-level sign test.",
  "Fixed n; single pass.", "offline",
  "False-refusal rate above 0.1 (one-sided test, Holm-adjusted p < 0.05 for exceeding), or any metric moving under "
  "the null control, or any roundtrip loss after the fix.",
  "C07 may state the measured false-refusal rate with its interval; C13 and C08 may cite the null, graded and "
  "roundtrip results on varied material.",
  "C07 reports the false-refusal rate as not distinguished from 0.1 at this n.",
  "C07-R1 is narrowed: the edit check refuses safe edits at the stated rate, and the paper says so.",
  weight="contrast", family="C07")

X(61, "Operator-authored plans vs direct note lists (optional)",
  "Optional: for the 30 tuning prompts, do MGL plans written by a Claude desktop operator session meet the stated "
  "attributes more often than direct note lists written by the same session?",
  ["C01-R1", "C01-R2"], ["R6-227"],
  "Optional and non-blocking; never a predecessor of the pack or the round, and an outcome of not_run blocks nothing. "
  "One operator session (model id and date recorded) following the R6-181 guide writes, per prompt, one MGL plan and "
  "one direct note list in a counterbalanced order; plans are realised with `studio reproduce` (R6-009), note lists "
  "rendered to SMF and imported; both scored by R6-007 against the R6-220 attribute sidecar. Never pooled with the "
  "recorded API arms; no API spend.",
  "Unit = prompt, n = 30 paired; precision only, MDE stated before the run.",
  "Prompt-level stated-attribute satisfaction, plan minus note list (descriptive paired difference).",
  "Per-attribute satisfaction; registry metric values on both forms (descriptive); editing effort (statements vs notes written).",
  "Paired differences with percentile bootstrap 95% CI (10,000, seed 20261203); descriptive only and outside every "
  "claim family, since an optional entry that is not run must not enter a Holm family.",
  "Fixed n; single pass; may be not_run.", "offline",
  "Plans not above note lists on stated attributes (CI includes 0).",
  "C01 may cite an operator-authored contrast as an illustration, labelled with the model id and date.",
  "Reported as no difference distinguished at the stated MDE.",
  "Note lists meet the attributes more often: stated as a limitation of C01-R1.",
  weight="contrast")
