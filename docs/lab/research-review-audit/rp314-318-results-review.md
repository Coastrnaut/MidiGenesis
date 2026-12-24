# RP-314, RP-316, RP-317 and RP-318: what the recorded results already answer

2026-12-22 (EST). Research review of recorded offline results. Nothing was run except one standard-library script that
reads recorded files; no product program, no paid call, no model reply text, no frozen result or registry edited.

**Read this first**

- Every number here is exploratory. The tables marked "new" were made after the results were known. They move no claim.
- The recorded results are the runs of record on build 3190b5597. The eight `result.json` files cited below are
  byte-identical in the repository and in `C:/GIT/MidiGenesis-out/rc1/offline/Exx-r2/E-xx/`.
- `pending-triage.tsv` (rows 104, 106, 107, 108) already lists RP-314, RP-316 and RP-317 as "closed by decision"
  (rulings §174, end of experiments) and RP-318 as "engineering". The ledger still says pending. The verdicts below judge
  the acceptance text against the evidence; they do not overrule that decision.

| Item | Acceptance met by recorded evidence | Missing | Verdict |
|---|---|---|---|
| RP-314 | E47 mention and stop rates; mock critique rate | rate for stored critiques | stays open |
| RP-316 | E09, E10, E11; shares by plan, seed and interaction (new tables) | a ruling that the new tables count as study 4 | can close after that ruling |
| RP-317 | E03, E17; label matching rule | an adherence feature set that no tool reports | stays open |
| RP-318 | none in substance (E07 saw no difference to confirm) | a comparison of the composition with its first export | stays open |

**Files.** Result files are in `docs/lab/engineering/rounds/round6/results/E-NN/result.json`. The registry of the same
folder is `registry.json`, sha256 a8f18e1d46d6e1b7b8a086dcb206aec52d2510ab57ebb8016723166cac898f22.

| Entry | sha256 of result.json |
|---|---|
| E03 | 4f333cf11a0262d07e2173df0026d66e694933916f05d2a495f81fcfc9317bdf |
| E07 | aba1807f0df829a937a8cad18d1cb7055356fdafde74feba778938b0c3ec6b9e |
| E09 | ab4f9dbbccdc314ea3e62ac564e1165c7c3cf712d4d7ebbbe2720ee5c56eefcc |
| E10 | 33671abc9de1500cc18bb29024da868858cd5eebb5e7bcd1241efa4483285588 |
| E11 | 28c842d98b03c7a0e51627be98eff0ba38e102f6a21346b0ba20cedfd6f0989a |
| E17 | 54fdf5625dcc43c88587e4e20959030907d65f106dfbc4ba603d0379429e4f09 |
| E47 | d0b212c547337dee7508e16badaa52ca3f2644c0638a6aab270a7ffce0ab5760 |
| E48 | cad3f5d3d5b46705a44195b3e0326711ee222813220afa9cdc29b471ebf9b6c7 |

**New tables.** Script `rp314_318_results.py`, output `rp314-318-results-tables.txt`, both beside this file. The output
ends with the sha256 of the main files it reads. The recorded replies under each `recorded/` folder are read too and are
not hashed one by one. Repeat from the repository root:
`python -I docs/lab/research-review-audit/rp314_318_results.py C:/GIT/MidiGenesis-out`

## RP-314 Critique and explanation faithfulness

Acceptance: "E47 reports critic mention and stop rates on planted faults; stored and mock critiques carry a described
unsupported-statement rate."

**Met: mention and stop rates (E47).** The rule-based critic, at its shipped threshold 0.15, on 283 scored pairs of 288:

- It mentions the planted place in 213 of 283 pairs (75.3%). The registered contrast against a random locator is +0.102
  [0.067, 0.144], p 0.00014, 24 songs.
- It stops mentioning the place once the fault is gone in 52 of those 213 (24.4%). The result file gives the other side:
  161 of 213 still flagged (75.6%).
- "Once the fault is gone" means the original song, because undoing the planted edit restores it. So in most
  pairs the critic was already flagging that place before the fault.

New table, by fault type:

| Fault | Mentioned | Stopped after the fix |
|---|---|---|
| Bass notes outside the chord | 47 of 48 | 21 of 47 |
| Notes outside the key | 48 of 48 | 15 of 48 |
| Flattened velocity | 32 of 48 | 10 of 32 |
| Inserted leaps | 42 of 45 | 5 of 42 |
| Density spike | 23 of 48 | 1 of 23 |
| Register collision | 21 of 46 | 0 of 21 |

The finding behind this item says the critic "stops after the fix". The evidence does not support that as a general
statement. The rates are reported, which is what the acceptance asks.

**Met: mock critiques (E48).** Faithful mock text: 0 of 120 statements flagged. Mock text with planted errors: 120 of 120
flagged. The checker itself caught 200 of 200 wrong or unsupported template statements and flagged 0 of 200 true ones.

**Reported, unexplained.** On the rule-based critic's own sentences the checker called 377 of 709 (53.2%) contradicted and
0 unsupported. The design expected none. Whether the critic or the checker is wrong is not known.

**Not met: stored critiques.** E48's stored part did not run (`/stage2/stored/run` is false: module `stored_subset` not
found). No rate exists for any critique written by a model. Two obstacles remain, apart from the import path:

- The frozen list (`tests/r6/critique/stored/manifest.json`, 6 items from 2 critiques) pins the original MG-642 files,
  which were lost. A regenerated MG-642 run exists, but it holds different critiques under other hashes.
- Only the product's checker gives the labels, so this needs a new offline run (0 USD) with a new item list. It would be
  a new measurement with a very small n, not a repair of E48. Research did not open the regenerated replies.

**Verdict: stays open because** the stored-critique rate has never been measured and needs a new offline checker run.
Everything else in the acceptance is met.

## RP-316 Selection honesty and plan versus seed sensitivity

Acceptance: "E09-E11 reported; study 4 gives variance shares by plan, seed and interaction with engine-family strata."

**Met: E09, E10 and E11 are reported** (registry, and manuscript Section 6.2).

- **E09.** Share of composite variance between briefs: ICC 0.996 [0.989, 0.999], 24 plans x 20 seeds. In 5 of 24 plans the
  seed does not change the composite at all.
- **E10.** Does optimising the composite exploit it? Shift 0 [0, 0], p 0.125. Only 3 of 24 songs differed, so p could not
  go below 0.125. This is a result without information, not evidence that exploitation is absent. Guarded and unguarded
  campaigns had the same 3 events.
- **E11.** Each of four rankers picked a passing candidate in 36 of 48 pools; 0 pools differed. All candidates of a pool
  share one pass value, so the rankers could not differ. It does not test the finding that selection changes adherence.

**Study 4 was never run as a study.** Its sketch (`docs/lab/round7/study-draft.md`, S4) is marked not activated. It asks for
the share of note-event distance due to plan and to seed, with engine families as strata. Recorded files allow this, so the
tables were made now (new, exploratory):

| Measure | Data | Plan | Seed | Plan x seed |
|---|---|---|---|---|
| Composite | E09, 24 plans x 20 seeds | 99.6% | 0.0% | 0.4% |
| Notes: onset and pitch | E17 default arm, 24 plans x 5 seeds | 92.3% | 0.5% | 7.3% |
| Notes: onset, pitch, length, velocity | same 120 files | 59.5% | 2.2% | 38.3% |

- Distance between two songs is 1 minus the F1 of their note lists. Leaving out each plan in turn moves the plan share only
  within 91.8% to 93.9%, and 57.7% to 60.8%. The note counts read from all 120 files equal the recorded counts.
- Two seeds of one plan differ by a median of 0.044 (range 0.000 to 0.506) on onset and pitch.
- There is one song per plan and seed and the engines are deterministic, so "plan x seed" is the real interaction, not noise.

Engine-family strata, by track (E17, onset and pitch):

| Family | Tracks | Never changed by the seed | Mean distance between seeds |
|---|---|---|---|
| Contour (melody engines) | 7 | 0 | 0.371 |
| Drums | 17 | 2 | 0.152 |
| Accompaniment | 18 | 16 | 0.074 |
| Pad | 5 | 3 | 0.073 |
| Bass | 23 | 23 | 0 |
| Arpeggio | 2 | 2 | 0 |
| Written in the plan, no engine | 26 | 26 | 0 |

**Plan variants of one brief.** In the table above each plan answers a different brief, so "plan" and "brief" cannot be
separated. E44's recorded realisations help: the same 24 songs with 4 engine sets and 5 seeds, where only the engines change
(rules fixed beforehand in `contracts/engine-families.md`). Over 93 product metrics, the mean shares are: brief 65.0%,
engine set 33.9%, seed 0.3%, engine set x seed 0.8%. E44 has no result of record (`not_run`, the analysis timed out). Only
its 480 recorded realisations are used here, and some of its cells fell back to another engine.
File: `E44-r2/E-44/realisations.json`, sha256 91a1b911651596af6a83d3bb41bd3ba048aab55ccbb38d8c3066a94ae90ced8f.

**Limits.** The plans are fixed text; nothing is said about a model writing the plan again. Note distance between different
briefs is close to its maximum, which raises the plan share. The metric shares come from the product's own metrics. A
study with several different plans per brief, compared on notes, would need a new run.

**Verdict: can close after** a research-lead ruling that these exploratory tables satisfy the study 4 clause, with the
sentence that plan and brief are not separated on notes. If the lead wants several plans per brief compared on notes, the
item stays open for a new run.

## RP-317 Plan-field realisation and brief adherence features

Acceptance: "E03 and E17 reported; brief-adherence features frozen and overlap-checked against the tool list; section-label
matching rule named."

**Met: E03 and E17 are reported.**

- **E03.** Null result. Median rank correlation between set and measured value: density 0.997, energy 0.996, velocity
  0.996, swing 1.0, TENSION 0.993 [0.990, 0.997]; p 0.00057. The outcome is null because swing has 60 settings that changed
  nothing (share 0.083). The product measured itself.
- **E17.** Null result. Cadences at section ends, boundary-aware minus current engine: 0 [0, 0], p 1.0; 0 of 24 songs
  differed, and in 12 of 24 no section end could be judged.
- Neither entry tests the plan fields CADENCE or recurrence, which the finding behind this item also names.

**Met: the matching rule is named.** `docs/lab/engineering/rounds/round6/contracts/adherence.md` (sha256
1a13fead6ef8795dc75fafb41589e21b08469d74590210c4d897b85a2ef1d2f7): sections are judged by count and by bars in order.
Labels are compared after folding case and treating a space as an underscore (`label_match`), reported, and never decide a
verdict. A brief that says "second verse" is therefore not matched to `VERSE_2` by name; only count and order count.

**Not met: independent features.** The product has a fixed adherence contract with six fields. A static overlap check
against the MCP tool list (new; tool descriptions in `src/mcp/tools/`, no tool was run) finds every one of them reported by
a tool, and also the four quantities the finding asks for:

| Quantity | Reported by |
|---|---|
| Tempo, metre, key, length, sections, chords (the contract's six fields) | `evaluate.adherence` with a plan |
| Section lengths | `score.sections` |
| Register | `arrangement.roles`, `score.summary` |
| Density | `arrangement.density` |
| Instrument roles | `arrangement.roles` |

So the overlap is 10 of 10, not 0. `score.notes` returns the notes themselves, so any note feature could be derived from a
tool reply. The stricter two-way check (static and dynamic) was designed for the later 400-song study
(`agents-1210b/b19-study400-design-v2.md`, section 2.5); no completed check or frozen independent set was found.

**Verdict: stays open because** no frozen brief-adherence feature set passes the overlap check. It needs a new feature
definition that names which tools are offered, then the dynamic check on the study build.

## RP-318 Export fidelity drop report

Acceptance: "E07 drop report lists every difference, each confirmed by two comparison methods."

**What E07 recorded.** 68,580 of 68,580 notes kept in 50 songs; tempo and metre equal in 50 of 50; 0 unreported
differences. Both comparison methods ran (exact event comparison, and onset and pitch F1) and both saw 0 differences.

**Why this does not meet the acceptance.** E07 compared the first exported MIDI file with its own re-import and re-export.
All 50 file pairs are byte-identical (checked by sha256). Losses between the composition and the first file are outside the
comparison.

**New count.** The export reports of the same 50 songs list 905 items in total, at least one in every song (719 in the 26
engine fixtures, 186 in the 24 written songs). E07 matched 0 of them to an observed difference. So the reports do list
export differences, and none of the 905 has been confirmed by either method.
File: `E07-r2/E-07/units.json`, sha256 f534da1a4572ac9bbce6f9bb1e933ac6899f4de119ae4da3bf2d59720baba9d6.

**What cannot be recovered.** The export reports and the compositions were written to a temporary folder and deleted; only
their hashes and sizes remain. The kinds of the 905 items are therefore unknown here, including how many concern MusicXML
and how many concern MIDI. The composition's score hash differs from the re-import's in 50 of 50 songs, but that hash may
cover more than notes, so it is not counted as a loss.

**Also not measured:** MusicXML (no reader in that build), the decompile path, and the recorded plans that lost notes
earlier (sources absent).

**What a new run needs** (offline, 0 USD): export the 50 songs again and keep `composition.json`, `full_composition.mid` and
`export_report.json`; compare the composition with the first file by both methods; require every difference to match a
report item and every note-level report item to match a difference. MG-2613 is the nearest open engineering item.

**Verdict: stays open because** the 905 listed items were never compared with an observed difference, and the files needed
for it were not kept.

## Not checked

- No product program was run, so tool replies were judged from their declared descriptions only.
- Model reply text, raw request logs and paid-run checkpoints were not opened. E43 and E63 were not touched.
- The random-locator expectation and the registered intervals and p values are quoted from the result files, not recomputed.
- The cause of the 53.2% in E48 was not investigated.

**RP-317, 24 December 2026 (R191, EST).** An independent brief-adherence set of 12 features (A01-A12: section lengths and
count from boundaries detected in the notes, register against the brief's ranges, density and active parts against the
brief's levels, roles classified from notes and channels, and the plan fields TENSION, CADENCE and recurrence), with two
matching rules (M1: sections by count and order, labels never read; M2: parts by a notes-only role classifier) and one
provenance rule (P0: brief values transcribed before any song is read), was frozen at 18:04 EST as
`MidiGenesis-tmp/research-r/R191/features.tsv` (sha256 f571a5ff5dd9c9a4a4ea617f7be3b763b8e004ba7c52c866fbe0f38fc83dca65)
before any tool or metric definition was read. A static overlap check against the MCP tool list (src/mcp/tools/), the metric
registry that evaluate.metrics exposes and the structure-adherence checks of evaluate.adherence, at research/paper
f67e2e82a (no tool run), found that no tool computes any of the 12 as defined (0 of 12 exact). 8 of 12 are near: a tool
measures the same quantity against a plan or brief target but reads the score's declared sections, declared track roles or
motif tags instead of the notes (A02, A03, A06-A10, A12). 4 are related only (A01, A04, A05, A11). Table:
`R191/overlap.tsv` (sha256 72e1be4f9cb137eb55528383dd9651be3e8c7c57afee504df450d0f07a8a092c). The set's independence
is therefore in its inputs, not in its concepts: a model that receives evaluate.adherence or energy and tension metric
replies gets feedback on the same quantities, and score.notes lets it derive any feature. Limits: the set was designed by a
reader who had seen the tool names in rp314-318-results-review.md (not their definitions); no feature has been computed on
any song; the dynamic check (which tools a run actually called) is not done. The acceptance's "frozen and overlap-checked"
part is met for the static check; the item stays open for the dynamic check and a first computation on the study build.
