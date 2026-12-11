# B33: E31 deviation and method notes, draft rulings, and the exit 2 / exit 5 calls (2026-12-10)

Doc-only research agent. Outcome-blind. Nothing was built, run, spent, committed or edited except this file. No path
naming the holdout was opened, listed or searched. `operator.log`, `result.json`, `result.md`, `runner.log`, `raw.json`
and the `result` fields of the recorded envelopes were not read. This draft is for the research lead to rule on.

## 0. Sources

| Tag | Source |
|---|---|
| RUN | `C:/GIT/MidiGenesis-out/rc1/offline/E31-r2/E-31/` (run id 20261210T144304Z). Read: `deviations.md`, the process fields of `manifest.json`, `attempts.jsonl`, `steps.json` (call numbers only), `recorded/index.jsonl` (argv and exit), and the `error` field of the 288 non-zero envelopes |
| REG | `docs/lab/round6/experiments-r6.md` lines 550-577 at 3190b5597 (frozen entry E31, sha256 ceabaae6...) |
| PY | `scripts/experiments/e31/analysis.py` at 3190b5597 (the step list) |
| CPP | `tools/evidence/entries/e31.cpp` at 3190b5597 (the analysis the step list hands to; PY line 3 names it) |
| MAT | `docs/lab/round7/run-readiness-matrix-2026-12-08.md` line 35 (pre-run) |
| V2 | `docs/lab/paper/v2/deviation-log.md` row 28 (2026-12-06) and line 121 (2026-12-08) |
| B20 | `docs/lab/research-review-audit/agents-1210b/b20-offline-entries-integrity.md` (E31 section) |

## 1. Process facts (no result values)

- 72 cells = 24 album briefs x 3 seeds (20261203-20261205). Each cell runs arms A, B and C (PY 102-110).
- 3,096 studio calls, as in B20. By command (RUN `recorded/index.jsonl`):

| Command | Calls | Exit | Error code |
|---|---|---|---|
| `studio export` | 1,296 | 0 | - |
| `studio album add-track` | 864 | 0 | - |
| `studio album create`, `arc`, `relations`, `duplicates` | 144 each | 0 | - |
| `studio auto album` | 72 | 0 | - |
| `studio album links` (A, B and C, once per arm per cell) | 216 | 2 | `studio.usage.unknown_command` ("unknown studio command 'album'") |
| `studio auto log --run <log_run>` (arm A) | 72 | 5 | `orch.auto.run_unknown` ("no autonomous run 1 in this workspace") |

- Every exit 2 is `album links` and every exit 5 is `auto log`. No other call failed.
- The 216 `setup` attempt records are the 216 workspace imports (72 cells x 3 arms), all exit 0. They are not the 216
  exit-2 calls. B20's "equal to the 216 setup attempt records" is an equal count only, from the same 72 x 3 shape.
- Manifest: `exclusions` 0, `fallback_used` null, `methods_refused` [], `exit_code` 0.

## 2. The four notes

The notes are written by the frozen analyzer (CPP 42-52, `deviations()`), not by hand after the run. They were fixed
in code at 3190b5597, before the run.

### Note 1: album briefs derived from the songs

> "E31 deviation: R6-004 has no album-brief fixtures; the 24 album briefs are derived from the 24 R6-004 songs (album
> i = songs i..i+5, wrapping, in that order); the R6-104 prompt's 12 briefs are superseded by the entry's 24."

- REG says: "24 album briefs x 3 seeds x 6 tracks per arm; unit = album brief (seed mean); paired by album brief,
  n = 24" (REG 562) and "fixture set pinned by its manifest hash (R6-004)" (REG 570). It does not say where the briefs
  come from. The R6-104 prompt's 12 briefs are not in REG; RP-175 set n = 24 for E31 (commit ccf15607d).
- The derivation is mechanical and fixed in code before the run (PY 30-44, CPP constants `ALBUMS` 24, `TRACKS` 6).
  It uses only fixture songs. It does not depend on any measured value.
- Draft ruling: **disclose as a deviation (minor, no effect on the support predicate).** REG fixes n and the unit
  but not the brief source, so the derivation fills a gap rather than changes a rule. Because the note itself says
  "deviation" and supersedes a feature prompt's count, list it in the paper's deviation table with one line: briefs
  are overlapping windows of the 24 fixture songs, so adjacent briefs share 5 of 6 songs and the 24 units are not
  independent albums. That overlap is a precision point the entry's power text (n = 24, exact Wilcoxon) did not
  state. Research should say whether the overlap needs a sentence beside the MDE. With the primary not estimable
  (section 3), it has no numeric effect on the primary.

### Note 2: how arms A, B and C are realised and measured

> "E31 method note: B and C realise the songs with `studio album add-track` (independent offline realisation); A's
> songs live on `auto album` track branches without an album record, so A is measured from its own album checks."

- REG says: arm A is "album loop (R6-103: bible, relation plan, seams, motif map, sequencing, duplicate guard)"; B is
  "shared bible with songs realised independently and sequenced by classic-v1"; C is "independent songs without a
  bible sequenced by classic-v1". Conformance (relations, seams, palette, signature, motif coverage) is a secondary
  "for A, B and C" (REG 564).
- So B and C use the album commands (`create`, `add-track`, `arc`, `relations`, `duplicates`), while A's relation and
  duplicate secondaries come from the loop's own last check items (CPP 230-240). A and B/C are then scored by
  different code paths for the same named secondaries.
- Draft ruling: **accept as registered for the arm definitions, and disclose the measurement asymmetry.** The arm
  realisation matches REG's wording. The A vs B/C difference in how conformance is read is not in REG; it should be
  named beside any conformance or duplicate secondary that compares A with B or C ("A from its own loop checks, B and
  C from the album commands"). No effect on the primary, which reads `album links` for every arm.

### Note 3: B and C identical by construction

> "E31 limitation: the R6-004 songs declare no shared motif, palette or harmonic signature, so B's bible holds only
> the key set and tempo band and C's bible is the widest valid one; `album add-track` realises the same songs in both,
> so B vs C is reported with `b_c_by_construction` (a fixture limitation for research, not an effect)."

- REG says: "This entry owns the B vs C contrast (shared bible vs independent songs; the former E12 entry is removed),
  analysed once here, paired by album brief" and lists "B vs C on the primary (owned here; the paper's shared-bible vs
  independent-songs number)" as the first secondary (REG 560, 564). REG also says C is "independent songs without a
  bible", while C here has a bible (the widest valid one, PY 79).
- So the registered B vs C contrast cannot measure a shared-bible effect: both arms add the same song texts with
  `add-track`, and the bibles differ only in the tempo band (60-180 vs 20-300). This was declared before the run
  (MAT 35: "B-C degenerate by construction") and in the RC1 disclosure register (E31 item 2).
- Draft ruling: **disclose as a deviation (material to a registered secondary).** REG names B vs C as the paper's
  shared-bible number; the run cannot supply it. The paper must say the B vs C number does not exist as a contrast,
  that the cause is the fixture (songs declare no motif, palette or signature) and the realisation path, and that C
  differs from REG's "without a bible". It must not report a B vs C null as "no shared-bible effect". The former E12
  question is therefore unanswered in Round 6; research should say whether to carry it to the 400 USD design or
  Round 8 backlog.

### Note 4: exports for listening only

> "E31 method note: each realised song is exported with `studio export --format mid` only to keep it for listening."

- REG does not mention exports. The keep-every-song policy (owner 2026-12-05) requires the songs kept as .mid.
- The exports feed no metric (PY 51-58 keeps the file only; CPP reads no export envelope).
- Draft ruling: **accept as registered (method note, no deviation).** The 1,296 exports all exited 0. One custody
  point from B20 stays open and is not a ruling on this note: the 1,296 indexed .mid files live only in the
  `rc1-exec2` worktree, not in the bundle.

## 3. Exits 2 and 5: expected by design or needing an explanation

Exclusions: REG 569 says only "crash with recorded exit code, timeout" is excluded. CPP treats a call as crashed only
when the exit is null, 1, or non-zero with no envelope (CPP 205-207). Exits 2 and 5 came with an envelope and an error
code, so they are not exclusions under the registered rule. `exclusions: 0` is consistent with REG. They make a value
missing, which is a different thing from an excluded unit.

### Exit 2 (`album links`, 216 of 216): expected by design, but REG does not say so

- PY 77 and 90 call `album links` and never check its exit.
- CPP was frozen with a blocker text: "the build has no cross-track link command (`studio album links`: R6-019
  all-voice links between album tracks with the R6-099 chance baseline); proposed as a new product feature, see the
  MG-788 plan" (CPP 35-37, constant `BLOCKER`). CPP 211-218 reads a non-zero `links` exit as a status, not a crash.
- The pre-run readiness matrix records "Primary not_estimable (no `album links`)" (MAT 35). The RC1 disclosure
  register lists it as item 1 for E31.
- So, like E08's timeouts, the exit 2 calls are anticipated by the frozen code and by pre-run records. Unlike E08,
  the frozen entry text does not anticipate them: REG 563 names a primary that only `album links` can supply, and
  REG 564 names B vs C, A vs C and A-B contour secondaries from the same command. Every link-based metric in REG has
  no source on this build.
- Draft ruling: **expected by design; disclose as a deviation from REG.** The paper states the primary and all
  link-based secondaries are not estimable because the build has no `album links` command, that this was known and
  recorded before the run (MAT 35, CPP `BLOCKER`), and that E31 keeps p = 1 in the C18-R2 Holm family. One wording
  point for the lead: the envelope says "unknown studio command 'album'" although other `album` subcommands ran with
  exit 0; the message names the group, not the missing subcommand. Harmless, but it should not be quoted as "no album
  commands".

### Exit 5 (`auto log`, 72 of 72): not anticipated; needs the lead's facts

- PY 75 calls `auto log --run <log_run>` with the `log_run` value from the `auto album` envelope and ignores the exit.
  CPP 242-252 reads the log only on exit 0, to get A's `sequence_percentile`; otherwise the value stays null.
- Nothing in REG, PY, CPP, MAT, V2 or the disclosure register says `auto log` is expected to fail. The error is
  `orch.auto.run_unknown`, "no autonomous run 1 in this workspace", in all 72 cells. The run id handed back by
  `auto album` is not one that `auto log` finds in the same workspace.
- Effect by code path only: the registered secondary "percentile of A's chosen order among all 720 orders"
  (REG 564) has no source in any cell, because CPP reaches its only reader only on exit 0. B's classic-v1 order
  percentile comes from `album arc` (all exit 0) and is not affected.
- Draft ruling: **needs the lead's facts, then disclose.** Questions for the lead: (a) does `auto album` write its
  run log where `auto log` looks (same workspace store, same run id numbering), or is this a product bug in the
  frozen build; (b) was this seen in the 2026-12-08 development runs of `auto album` (V2 line 121 says only `auto
  album` and `album duplicates` exits were seen); (c) does any other entry call `auto log` after `auto album` on this
  build. Until answered, the paper should list A's order percentile as not available (cause under review), not as a
  value. It is a crash-free missing value, not an exclusion, under REG 569.

## 4. Summary of draft rulings

| Item | Draft ruling | Effect |
|---|---|---|
| Note 1: derived briefs | Disclose as a minor deviation; add the window-overlap sentence | None on the predicate |
| Note 2: arm realisation | Accept arms as registered; disclose the A vs B/C measurement asymmetry | Conformance and duplicate secondaries only |
| Note 3: B = C by construction | Disclose as a material deviation from a registered secondary | B vs C (the paper's shared-bible number) not available |
| Note 4: exports for listening | Accept as registered | None |
| Exit 2, `album links` x 216 | Expected by design (CPP `BLOCKER`, MAT 35); disclose against REG | Primary and all link-based secondaries not estimable; p = 1 in C18-R2 |
| Exit 5, `auto log` x 72 | Needs the lead's facts, then disclose | A's 720-order percentile not available |
| Exclusions 0 | Consistent with REG 569 | - |
