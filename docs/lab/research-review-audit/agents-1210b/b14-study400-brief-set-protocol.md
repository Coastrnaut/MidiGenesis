# B14: protocol for the fresh, sealed brief set of the 400 USD tools study (row NR1)

Date: 2026-12-10 (EST). Author: research agent B14 for the research lead. Doc-only proposal. It writes no brief,
seals nothing, draws no seed, allocates no MG id and spends nothing. Nothing was built or run. No RC1 outcome, study
output or brief text of any earlier set was read for this file (tuning.json and prompt_attributes.json were read for
their structure and attribute fields only; one album fixture for its JSON shape only). The sealed RC1 holdout is
excluded: it was not opened, listed, searched or hashed, and this protocol never compares against it (section 4.6).

Read on research/paper at 7bb98875a: agents-1210b/b2-study400-tools-design.md (sections 2, 6, 7, 8, 9, 10; row NR1,
NE3); agents-1210/a8-study400-plan.md (rows R04, R19-R21, E17); r14-brief-authoring.md ("KIT"); r14-audit-rules.md
("RULES"); study400-exploratory-design.md section 2 ("EXPL"); agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md (which
prompt sets and seeds T1, T1b, T2, RR and O used); midi-frozen-vs-optimised-draft.md (O, M3);
docs/lab/engineering/protocol/prompts/tuning.json; scripts/experiments/prompt_attributes.json (rule r6-attr-1);
include/midigenesis/generators/song.h `ComposeRequest`; src/cli_ws/ws_cli.cpp `compose` options.

## 0. Summary

- **Pool.** Write about 230 drafts. Seal at least 215 that pass every check: 10 go to the pilot by a seeded split
  after sealing, and at least 205 stay in the withheld main set (at least 195 are required, 1.3 x 150).
- **Authors.** Fresh doc-only agent sessions with no project context, started and supervised by a brief custodian
  session. The research lead, who analyses the study, never sees a brief text or a per-brief attribute before the
  main block ends. Engineering never sees them either.
- **Grid.** Six genre families, mode, tonic, metre, tempo band, length class, section count, track count and a
  computed difficulty tier, filled from a slot plan fixed before writing (section 3).
- **Overlap.** The MG-1110 audit tool with the RULES text measures T1-T5 and thresholds, run against every earlier
  brief set except the holdout, plus an attribute-duplicate rule. Run per tranche and once over the whole pool
  before the root seal. Required result: 0 open flags, 0 hard flags, 0 exact duplicates, 0 attribute duplicates.
- **Seal.** Canonical JSON, per-brief sha256, tranche archives, one root manifest. The root hash is committed
  (hash only). The custodian holds the archive. The pilot subset opens after the salt reveal and NE1-NE7
  qualification; the main set opens only after the pilot triggers are recorded and n is fixed.
- **Seeds.** One fresh seed per brief, derived from a salt that the PM draws and commits by hash before the seal and
  reveals after it. Nobody can see both the salt and the briefs before the seal. Every earlier seed is excluded.
- **Format.** `mg.study400t.brief/1`: prose plus the structured fields that NE3 maps onto `ComposeRequest`
  (preset, key, tempo, metre, form, roles, seed), with fixed reduction rules for the NR3 form ladder.
- **Effort.** About 35-60 agent hours, about 3-4 working days wall time, gated by NE3's contract and MG-1110.

## 1. Roles and what each may see

| Role | Who (recommended) | Sees | Never sees before the main block ends |
|---|---|---|---|
| Brief custodian | A fresh agent session started by the PM for this job only, with no RC1, Round 8 or study context (owner question BQ1; fallback: the owner) | The kit, every draft and sealed brief, every overlap source, audit details | Any study output, any RC1 result, the salt before its reveal |
| Authors | Fresh doc-only agent sessions started by the custodian (not forks, so they inherit no context) | The kit, their own slot list, their own drafts | Other authors' briefs; any earlier brief set; RC1 results; the fullsong request template and check-draft text; the guard list and bands; the study hypothesis direction |
| Salt holder | The PM session | The salt; hashes and counts | Any brief text or per-brief attribute |
| Analyst | The research lead session | This protocol, the kit, counts, flag counts per code, grid tallies, hashes, the seed exclusion list | Brief text, per-brief attributes, per-brief seeds, the pilot/main assignment per id |
| Engineering | Lead and agents | Schema and field names; hashes | Any brief of this pool (NE3 and NE7 qualify on their own fixtures or on tuning.json, never on this pool) |
| Operator | Engineering operator under a PM brief | The pilot subset after it opens; the main set after it opens | Either set before it opens |
| Owner | Owner | Counts and hashes; anything as custodian if BQ1 names the owner | |

Channels. Drafts go from authors to the custodian's intake folder, which lies outside every repository worktree and
outside MidiGenesis-out. Authors hand back to the custodian only. Their final reports carry brief ids, sha256 values
and counts, never text. The custodian reports to the PM and the research lead with counts, codes and hashes only.
Nobody searches agent transcripts of the authoring or custodian sessions until the main block ends.

## 2. How briefs are written

### 2.1 LLM-assisted authoring: allowed, with stated limits

- The owner's "Exploratory, dev briefs" decision (EXPL 2.1) makes research AI sessions the authors. So authoring by
  Claude Code agent sessions is allowed. It is the only route. No human volunteer is assumed.
- Authoring runs inside Claude Code sessions. It never uses the study's API keys, a provider route of the product,
  LM Studio or any paid call. It spends nothing from the 400 USD.
- Each brief carries KIT A15 form AI: "Written by the project's research session (an AI agent). It copies no song,
  melody, chord chart or text, imitates no artist, and names no real person or work."

### 2.2 Leak and bias risks, and their controls

| # | Risk | Control | Left open (stated in the paper) |
|---|---|---|---|
| L1 | The author knows RC1 results or Round 8 changes and writes briefs that suit or avoid them (EXPL 2.1) | Fresh sessions with no context; kit contains no result; authors never open the repository | The authoring model's general knowledge |
| L2 | An author reads an earlier brief set and reuses its wording | Authors work in an empty scratch folder holding only the kit; the audit (section 4) is the control, not the instruction | Unread similarity below the thresholds |
| L3 | Same model family writes and answers the briefs, so wording habits may suit the model (EXPL 2.1) | None possible inside this design | Yes; direction unknown; affects both arms equally |
| L4 | Briefs drift toward one template ("formula" briefs) | Prose carries no numbers, key names or section counts (2.3); T3 masked and T5 containment; the M4-like signature rule (4.4) | Thematic sameness below the lines |
| L5 | The model regurgitates real titles, artists, lyrics or known tunes | No melodies or chord charts in any brief; M5 names screen and the custodian's read; banned "style of" wording | Short generic phrases |
| L6 | Briefs that favour one arm (for example asking to "check" or "analyse" the music, which mentions what tools do) | Banned process vocabulary (2.3); authors are told only "full-song briefs for a generation study" | None known |
| L7 | Brief text reaches engineering, who could fit Round 8 work or the oracle to it | Pool lives outside every repo until the main block ends; NE3/NE7 never use it | None known |
| L8 | Brief text or attributes reach the analyst | Hash-only reports; analyst never opens the intake folder or the archive | None known |
| L9 | Research steers seeds, order or the pilot split by rewording briefs (EXPL 2.5 limit m6) | Salt commit-reveal by the PM (section 6) | Closed by design |

### 2.3 What a brief contains (author fields)

The author fills one record per slot. The slot fixes every structured value (section 3). The author writes only the
prose and the role list, inside the slot's limits.

| Field | Rule |
|---|---|
| `prompt_text` | 40-100 words, English, the author's own words. Describes mood, energy arc, instrument character and texture. **Not allowed:** any digit or number word; key, tonic or mode names; tempo, BPM, metre, bar or duration words; names of real people, artists, bands, composers, works, labels, films, games or places used as style labels; "in the style of", "like", "inspired by" with a name; lyrics; URLs; MGL keywords; process words from the frozen banned list (at least: tool, tools, check, verify, validate, analyse, analyze, evaluate, metric, score (except "film score"), plan, draft, repair, critique, revise, MCP, AI, model). |
| Section references in the prose | Only the words "opening", "peak" and "ending" (and plain synonyms on the frozen list), because rung 2 keeps exactly those three sections (5.3). Other sections may be implied ("it grows", "a quiet turn") but not named. |
| Instrument references in the prose | Only instruments of the roles that rung 3 keeps (5.3). The other roles may exist in `roles` but are not named in the prose. |
| `roles` | 3-7 `TrackRole` names from the slot's count, each supported by the slot's preset on the qualified release (Drums, Bass, Piano, Lead, Pad, Strings, Arpeggio, Guitar, Winds, Brass, Chords, Percussion; not Other). No duplicates. |
| `form` labels | Section labels from the closed list accepted by the release's form parser (fixed at kit freeze), with the slot's bar counts. |

There is no THEME, melody, chord chart, harmony text or MGL plan in any brief. So RULES M1, M2 and M3 have nothing to
compare, and the corpus fingerprint check is moot (as EXPL 2.2 ruled for the main list).

### 2.4 Author steps per brief

1. Read the slot (family, preset, key, tempo, metre, form, role count, difficulty tier).
2. Write the prose and role list.
3. Run the author checklist (KIT 1.7 items 1-3, 9 and 18-19, as adapted here, plus: no banned word; prose names only
   kept roles and kept sections; prose does not contradict the slot).
4. Save the record to the intake folder. Hand back the slot id and the record's sha256.

An author writes at most 40 briefs, so no single author writes more than about a fifth of the pool. The author code
(`AU01`...) is recorded per brief, and an author-level sensitivity count is pre-declared (KIT 6.4).

## 3. The attribute grid and the slot plan

### 3.1 Axes and targets (for the sealed pool of about 215; counts scale with the pool)

| Axis | Levels | Target |
|---|---|---|
| Genre family | G1 electronic dance (house, deep_house, techno, progressive_trance, drum_and_bass, breakbeat, halftime_bass); G2 hip-hop and R&B (lofi_hiphop, boom_bap, trap, rnb); G3 pop and rock (pop, rock, progressive_rock, synthwave); G4 jazz; G5 orchestral and film (classical, cinematic, piano_solo); G6 ambient and experimental (ambient, experimental) | G1 20%, G2 16%, G3 19%, G4 12%, G5 20%, G6 13% (each within plus or minus 2 points). Presets inside a family as even as the counts allow. No preset above 12% of the pool. The preset list is confirmed against `midigenesis presets` on the qualified release at kit freeze; a missing preset's share moves to the others in its family. |
| Mode | major, minor | 50% each, plus or minus 5 points |
| Tonic | 12 pitch classes | Every pitch class used; each 6-10% of the pool |
| Metre | 4/4, 3/4, 6/8, 2/4 | 60%, 15%, 15%, 10% (plus or minus 3 points). A family-metre pair that fails the feasibility compile (7.1 A4) moves to another metre of the same family. |
| Tempo band (BPM) | 60-79, 80-99, 100-119, 120-139, 140-180 | Each 15-25%. A slot tempo stays inside the preset's declared tempo range where the genre profile has one. |
| Length class (rung 1 total bars) | short 96-119, medium 120-143, long 144-160 | About one third each |
| Section count (rung 1) | 4-9 sections, each 4-32 bars, a multiple of 4 bars (2 bars allowed only in 3/4 and 6/8 intros and endings) | 4-5: 35%, 6-7: 45%, 8-9: 20% |
| Track count | 3, 4, 5, 6, 7 roles | 10%, 25%, 30%, 25%, 10% |
| Difficulty tier (computed, never authored) | One point each for: metre not 4/4; 6 or more roles; 7 or more sections; tempo below 70 or above 150; length class long. D1 = 0-1 points, D2 = 2, D3 = 3 or more | D1 35-45%, D2 30-40%, D3 20-30% |

Why these axes. They are the values the fullsong route and the offline oracle read (preset, key, tempo, metre, form,
roles) plus the size drivers of cost and failure (length, sections, tracks). Difficulty is a fixed formula on them, so
it is a report stratum and never a judgement.

### 3.2 The slot plan

- Before any author starts, the custodian generates the slot list: about 230 slots, each a full tuple of the axes
  above, with exact tempo and exact section bar counts. Generator: a deterministic balanced allocation (for each axis
  in a fixed order, a seeded shuffle of a level list built to the targets, then a repair pass for infeasible pairs),
  driven by a **kit seed** = sha256("mg.study400t.slots/1" || kit sha256). The kit seed is not the salt and decides
  nothing after the seal.
- The slot list's sha256 is part of the kit freeze commit (8.1). Its content stays with the custodian.
- A slot whose brief is dropped stays empty. It is never re-used for a new tuple after the first tranche seals.
- The sealed pool's actual tallies per axis are reported (counts only). A tally outside its target band is reported,
  not fixed by writing more after the root seal.

## 4. The overlap check (run before sealing)

### 4.1 Sources (frozen as a source register at kit freeze; each file named with its sha256)

| Code | Source | Path or holder |
|---|---|---|
| S1 | RC1 tuning prompts P001-P030; also the prompt set of T1, T1b and RR (b4: "P001-P030 only") | docs/lab/engineering/protocol/prompts/tuning.json |
| S2 | RC1 paper briefs | docs/lab/paper/exp/briefs.json |
| S3 | RC1 experiment briefs and fixtures named in docs/lab/round6/experiments-r6.md, including tests/fixtures/r6/album-briefs/*.json, tests/cli/studio/song/briefs/*.json, docs/lab/cycles/*/brief.json, tests/cli/studio/catalog/planted/prompts.md | repository files |
| S4 | M-lane briefs: m-batch-briefs-v1.txt (M0-M4, protocol O, O-min) and every later M-lane or production brief file | MidiGenesis-out midi/briefs/ |
| S5 | T2 briefs | MidiGenesis-out midi/briefs/t2-briefs-12.txt |
| S6 | A5 nine briefs and the R04 ten pilot briefs, if any exist at kit freeze (else the register says "none written") | research files named at kit freeze |
| S7 | Product prompt kit and examples: docs/lab/reference/mgl/model-reference.md worked examples, docs/mgl/grammar.md examples, docs/samples/*.mgl, the fullsong request template and check-draft text, the S, W and D template texts, the MG-060 offline reference description | repository files |
| S8 | Any other brief-like text committed under docs/lab since RC1 (for example songwriter-guide examples), found by a filename and heading search that prunes every holdout path first | named in the register |
| S9 | Every other brief of this pool, all tranches | custodian |

The register lists each source with path, sha256 and brief count. Research may compile the S1-S8 path list (it reads
no text to do so); the custodian reads and audits. Any source added after kit freeze is audited against the sealed
pool, not the other way round (4.7).

### 4.2 Text measures and thresholds (RULES 2.1, unchanged)

Compared field: `prompt_text` of the new brief against the text field of each source item (S1 `text`; S2 `prose`;
S4/S5 the brief line; S7 each example's request text; S9 `prompt_text`).
Normalise: Unicode NFKC, lower case, every character not a-z or 0-9 to a space, spaces collapsed. Exact integer
comparison: "at least 0.50" means 2i at least u (RULES 1).

| Code | Measure | Line and tier |
|---|---|---|
| T1 | Jaccard of word 5-gram sets | at least 0.50, hard; n/a under 5 words |
| T2 | Jaccard of character 8-gram sets, spaces included | at least 0.50, hard |
| T3 | T1 and T2 after masking key names and numbers to one token each | at least 0.50: hard if both texts have at least 20 words, else review |
| T4 | normalised texts equal | hard |
| T5 | word 3-gram containment (shared / smaller set) | at least 0.50, review |

Because new prose has no numbers or key names, T3 mostly guards against an earlier prompt being reworded around its
values. Most S1 prompts are under 20 words, so a T3 match against them is a review flag.

### 4.3 Attribute-duplicate rule against earlier sets

- Attributes of earlier items come from rule r6-attr-1 (prompt_attributes.json): genre, key tonic, mode, metre, tempo,
  from text and hints only. For S1 the committed prompt_attributes.json is used as is. For other sources the same rule
  is applied by the audit tool; null stays null.
- Genre labels map to the six families of 3.1 by a fixed alias table frozen at kit freeze (unknown labels map to none).
- **Rule A1 (hard):** a new brief is an attribute duplicate of an earlier item when the family, tonic pitch class and
  mode are equal, and the tempo differs by at most 5 BPM, and the metre is equal or null in the earlier item. Any
  null in family, tonic or mode means no match.
- Disposition: the custodian changes the slot's tonic or tempo (never the prose) and re-audits. This is a values
  change, so it does not count as a REVISE round.

### 4.4 Attribute-duplicate rule inside the pool (RULES M4, adapted)

- Signature = (preset, tonic pitch class, mode, metre, tempo within plus or minus 10, the ordered list of section
  labels, the sorted role list).
- Any two briefs with equal signatures: hard (diversity). The later slot changes at least one part. The slot plan
  should make this rare; the audit is the check.

### 4.5 Names and banned words

- RULES M5 (fixed word list plus the custodian's read) on `prompt_text`, `roles` and section labels: any hit returns
  to the author.
- The banned process and number vocabulary of 2.3 is a lint, run before the overlap audit. Any hit: REVISE.

### 4.6 The holdout gap

The pool is not compared with the RC1 holdout prompts. Nobody handles them before the runs of record allow it, and the
owner chose "Skip and state why" for that check (EXPL 2.3 item 3). So a new brief could resemble a holdout prompt by
chance. The paper states the gap and the reason. No search, listing or hash of any holdout path is part of any step.

### 4.7 Dispositions, order and later sets

- RULES 6.1: hard flags close only by REVISE (at most two rounds) or REPLACE (same slot); review flags may also be
  kept with a K-reason code. The author is told the flag code and value only, never the matching source text.
- Order: per tranche of about 40, after lint and feasibility; then once over the whole pool before the root seal.
  The tool runs twice on the final pool and both reports must be byte-identical.
- After the root seal nothing is replaced. A hard flag found after sealing (for example from a late-registered source)
  excludes that brief from the main set and is logged; it is never replaced.
- Any brief set that research writes after the seal for another line (for example MIDI-lane production briefs) is
  audited by the custodian against this sealed pool before use, so the sets stay disjoint.

### 4.8 Tool

The audit is the MG-1110 overlap-audit tool (row E17), C++ in `mg_evidence`, Qt-free, deterministic, offline. It must
pass the RULES goldens (OA-1..OA-7, AR-T1..AR-T16, AR-M4a..d, AR-M5a..i) plus two new goldens for rule A1 (planted:
same family, tonic, mode and tempo 4 BPM apart flags; tempo 6 BPM apart does not) before it audits any tranche. No
hand-run or scratch-script substitute seals anything. Until the tool qualifies, the custodian runs intake and lint
only.

## 5. Format (matches the fullsong route after NE3)

### 5.1 Canonical record `mg.study400t.brief/1`

Canonical JSON: sorted keys, UTF-8, LF, no trailing spaces. One file per brief, named `<brief_id>.json`.

```text
schema            "mg.study400t.brief/1"
brief_id          "S4" + 6 hex digits, drawn by the custodian at intake; never the authoring order
title             equal to brief_id (neutral; ComposeRequest.title)
prompt_text       author prose (2.3)
preset            preset id from the qualified release's list (ComposeRequest.preset)
key               "<tonic>:<major|minor>" as `compose --key NOTE:scale` takes it (ComposeRequest.key)
tempo             integer BPM, 60-180 (ComposeRequest.tempo)
metre             "4/4" | "3/4" | "6/8" | "2/4" (meterNumerator, meterDenominator)
form              list of {label, bars}; rendered as "label:bars,..." (ComposeRequest.form)
roles             list of TrackRole names (ComposeRequest.roles)
reductions        {rung2: {form}, rung3: {roles}} derived by 5.3, never authored
attributes        {family, length_class, section_count, track_count, difficulty, tempo_band}, derived
author_code       "AU01"...
originality       KIT A15 form AI text
kit_sha256        sha256 of the frozen kit
```

The seed is **not** in the brief record. It sits in the seed file (section 6), so the brief hash is fixed before any
seed exists.

### 5.2 What NE3 must accept (acceptance items for engineering's NE3, proposed)

- `real_validation fullsong --brief FILE --brief-id ID --seed N --rung 1|2|3` (names as NE3 specifies) builds the
  ComposeRequest from the fields of 5.1 exactly as `midigenesis_ws compose` does from `--preset/--seed/--tempo/--key/
  --form/--title`, and sends `prompt_text` plus one fixed rendering of the structured fields as the request text, the
  same in both variants.
- An offline, no-send brief validator (a parse-and-build step that constructs no provider object) that refuses an
  unknown schema, a missing field, an unknown preset, role or form label, a role the preset cannot voice, or a
  `brief_id` mismatch. This validator is what 7.1 A2 runs. `fullsong --dry-run` is never used for it.
- The defaults stay byte-identical when `--brief` is absent (b2 NE4).
- If NE3 lands with different field names, the custodian converts the sealed records mechanically before the pilot;
  the conversion script, its sha256 and a per-brief hash map (old to new) are committed, and no content changes.

### 5.3 Reduction rules for the NR3 form ladder (fixed now, applied mechanically)

- **Rung 1:** the brief as written.
- **Rung 2 (3 sections, 64 bars):** keep the first section ("opening"), the peak section and the last section
  ("ending"). Peak = the first section whose label is on the frozen peak list (chorus, drop, peak, climax, and their
  parser aliases); if none, the middle section (lower middle for an even count). Bars are scaled to a total of 64 in
  proportion to their rung-1 bars, rounded to multiples of 4, each at least 8; rounding error goes to the peak.
- **Rung 3 (4 tracks):** keep roles in this priority order until 4 remain: Drums or Percussion (first present);
  Bass; the first harmony role present (Chords, Piano, Pad, Strings, Guitar); the first melody role present (Lead,
  Winds, Brass, Arpeggio); then fill from the remaining roles in brief order. Briefs with 4 or fewer roles are
  unchanged.
- The prose rule of 2.3 (only opening, peak, ending; only kept instruments) is what keeps the prose true at every
  rung. The lint checks it against the rung-3 role set.

## 6. Seeds

- **One seed per brief.** The pair (brief, seed) runs once in each arm (b2 section 2).
- **Salt (commit-reveal).** Before the root seal, the PM draws a 256-bit salt with the operating system's random
  source and commits only sha256(salt) in a dated commit. After the root seal commit exists, the PM reveals the salt
  in a second dated commit. The custodian (who sees briefs) never sees the salt early; the PM (who holds the salt)
  never sees briefs. This closes EXPL 2.5 limit m6 for seeds, order and the pilot split.
- **Derivation.** seed = 1,048,576 + (first 8 bytes of sha256("mg.study400t.seed/1" || salt || brief_sha256 || k),
  as an unsigned integer) mod (2^31 - 1,048,576), with k = 0, 1, 2... until the seed is in no exclusion list and
  unused in this pool. The range starts above 2^20, so it is far from every small hand-picked seed.
- **Exclusion list** (compiled by research from non-holdout records, committed with its sha256 before the salt
  commit): 0 (check seed); 1-8 (M batches, aisong, the offline reference default); 2, 3 (T1); 4, 5 (T1b, M3, O,
  O-min); 21-30 (RR-4); 31, 32 (RR-1, RR-2); engine seeds 1-5; 20261209 (bootstrap); the order and listening seeds of
  O4; every seed in RC1's registered entries, run manifests and MidiGenesis-out run configurations (holdout paths
  pruned before any walk); the kit seed. Holdout-run seeds cannot be read; the 2^20 floor and the 2^31 range make a
  collision with one of them very unlikely, and the paper states it.
- **Order and arm-first.** Pair order inside each set = sort by sha256("mg.study400t.order/1" || salt ||
  brief_sha256). The first arm alternates by position (P first at odd positions), fixed in the NE6 order file before
  any send (b2 section 2).
- **Seed file.** `seeds.json`: brief_id, brief_sha256, k, seed. Its sha256 is committed with the salt reveal. It is
  held by the custodian with the archive; research sees the hash and the count only.

## 7. Pilot split and opening

- **Split.** After the salt reveal, sort the sealed pool by sha256("mg.study400t.pilot/1" || salt || brief_sha256).
  Walk the list and take a brief into the pilot when its family has fewer than 2 pilot briefs, until 10 are taken;
  then, if any family has none, swap in that family's first brief for the last-taken brief of the largest family.
  Every other sealed brief is in the main set (at least 205 by section 0, never fewer than 195).
- **Retest.** The arm-P retest uses the first 8 pilot briefs in pilot order (b2 section 5, T3').
- **Pilot opens** to the operator after the split is recorded and NE1-NE7 have passed on the qualified release.
- **Main set opens** to the operator only after T1'-T5' are recorded and n is fixed (b2 checklist). The study uses
  the first n main briefs in pair order. The custodian confirms the root hash and every tranche hash at opening; the
  opening is a dated record.
- **Full text** is committed to research/paper only after the main block ends (and after the X06-style closeout if
  the owner wants it later). Until then a copy goes to MG-doc and one more copy outside every worktree, both
  encrypted with a key the custodian holds.

## 8. Sealing steps

1. **Kit freeze (dated hash-only commit, research/paper).** sha256 of: this protocol; the author kit (2.3-2.4 as an
   author-facing page); the banned word list; the peak list and section-label list; the family alias table; the
   preset and role lists from the qualified release; the slot list; the source register; the exclusion list;
   MG-1110's tool version and rules file.
2. **Intake.** The custodian assigns `brief_id`, converts each draft to canonical JSON, derives `reductions` and
   `attributes`, and checks every field rule.
3. **Lint.** Banned words, numbers, names (M5), kept-section and kept-role prose rule.
4. **Feasibility (offline, 0 USD).** For each brief and each rung: build the ComposeRequest through NE3's validator,
   then compose offline at the check seed 0 with a release binary copied out of any build tree (never a gate or slot
   binary). Pass when the composition builds, has exactly the brief's roles and bars, no empty track, and the export
   is a valid MIDI file. Codes only go back to the author.
5. **Audit** per tranche (section 4).
6. **Pack each tranche.** Files sorted by id; a manifest line per brief (id, sha256, tranche, author code; no text,
   no attributes); a deterministic archive (sorted entries, fixed times). sha256 of each file and the archive.
7. **Full-pool audit,** twice, identical reports.
8. **Salt commit** (PM, sha256 only), then **root seal:** one root manifest listing every tranche archive hash, the
   final audit report hash, the grid tally hash; its sha256 in a dated commit on research/paper and in protocol B
   (b2 amendment 006).
9. **Salt reveal** (PM), then seeds, order and pilot split computed by the custodian; seed file and split record
   hashed and committed.

## 9. Acceptance checks (all before the first pilot send)

| # | Check | Pass |
|---|---|---|
| A1 | Pool size | At least 215 sealed; at least 195 in the main set after the split (205 expected) |
| A2 | Schema | Every record passes NE3's offline validator; 0 refusals |
| A3 | Lint | 0 banned words, 0 digits or number words, 0 M5 hits, 0 prose mentions of dropped sections or roles |
| A4 | Feasibility | Every brief passes at rungs 1, 2 and 3 at check seed 0 |
| A5 | Overlap | 0 open flags; 0 hard flags left without REVISE or REPLACE; T4 exact duplicates 0 across S1-S9; rule A1 and the 4.4 signature rule 0 |
| A6 | Determinism | Two audit runs give byte-identical reports; two independent recomputations of every brief sha256 and the root hash agree |
| A7 | Grid | Every axis tally inside its 3.1 band, or each miss named in the seal report |
| A8 | Authors | No author code above 40 briefs; per-author counts reported |
| A9 | Seeds | All distinct; none in the exclusion list; recomputable from the revealed salt; salt hash matches its commit |
| A10 | Split | Pilot of 10, at least 1 and at most 2 per family where the rule allows; recomputable from the salt |
| A11 | Blinding | The analyst's and engineering's records show only hashes and counts; the custodian's log shows no study output read |
| A12 | Holdout | Statement in the seal report: not compared, not opened, not searched (4.6) |

## 10. Time and effort (planning values, untested)

| Step | Who | Effort |
|---|---|---|
| Kit page, lists, alias table, source register, exclusion list | research (lists) and custodian | 4-6 agent hours |
| Slot list generation and check | custodian | 1-2 agent hours |
| Authoring about 230 drafts at 5-10 minutes each plus self-check | 6 author sessions | 20-40 agent hours; about 4-7 hours wall |
| Intake, lint, feasibility (230 x 3 rungs offline compose) | custodian | 4-6 agent hours; compose time about 1 hour |
| Audit, REVISE and REPLACE rounds (expect 10-20% of drafts flagged) | custodian and authors | 5-8 agent hours |
| Seal, salt commit and reveal, seeds, split, records | custodian, PM | 2-3 hours |
| **Total** | | **about 35-60 agent hours; about 3-4 working days wall time** |

Dependencies that set the date, not the effort: NE3's contract (field names, validator), MG-1110 qualified with its
goldens, the qualified release's preset and role lists, and owner answers BQ1-BQ3. Authoring can start once the kit
is frozen against NE3's contract; it need not wait for NE3's implementation.

## 11. Open questions

| Id | Question | Recommendation | Who |
|---|---|---|---|
| BQ1 | Who is the custodian | A fresh agent session started by the PM for this job, with the owner as fallback; not the research lead, not engineering | Owner, through the PM |
| BQ2 | Is the salt holder the PM | Yes: the PM never sees brief text, and drawing a random value is not engineering work | Owner, through the PM |
| BQ3 | Pool size when n stays under 150 | Keep about 215: unused main briefs stay sealed and can serve a later study after a fresh audit | Owner |
| BQ4 | Number-free prose loses briefs that state tempo or key in words; accept | Yes: the structured fields carry them to the route, and it removes the formula-overlap risk | Research ruling (reversible until kit freeze) |
| BQ5 | Rung reduction rules (5.3) | Adopt as written; NR3 then picks a rung without any brief change | Research ruling with NR3 |
