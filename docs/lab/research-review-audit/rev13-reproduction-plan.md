# REV-13: reproduction plan for the RC1 exploratory runs (draft, research, 2026-12-09)

## Order 2026-12-09 (W, Linux, macOS)

The owner set the order. The PM relayed it verbatim on 2026-12-09: "ok first reporduce on windows, then on linux,
then on macos".

Research's ruling:

- Step W replaces the "Windows recompute check (diagnostic)" of the owner route below. It is reported as the first
  reproduction step. It is a same-host repeatability check. It is never called independent.
- No Linux leg runs before W is complete and reviewed by research. The Linux build may happen earlier, outside the
  quiet window and outside E13 and E26.
- The macOS step is the new A-ind. It replaces the earlier "independent second Windows host" (sections 1, 6, 8 and
  the route table below).
- Commands: [trackA-commands.md](trackA-commands.md), written separately. This plan holds no commands.

| Step | Label | Legs | Inputs | Tolerance set | Row status | Gate to the next step |
|---|---|---|---|---|---|---|
| W | "same-host recomputation (Windows, same frozen binaries)" | W (the old A1, section 3): recompute every reported RC1 number from the stored outputs | The frozen bin-root binaries (manifest cddd8b152, 46 files), checked first. The same inputs as A-L2: stored outputs of the 40 offline entries, the RP-031 stages and R-1 to R-6 (paid part after research's last evidence line). Zero paid calls. | Exact equality on every compared value (section 3, A1 column, on the record's ucrtbase). No tolerance. | Owner approved 20:34 EST ("Approve the entry (Recommended)"); row on main at eaaf3d76d (item 40 / row 39, byte-checked) | W complete and reviewed by research before any Linux leg runs |
| Linux | "same host, same commit, alternate OS and toolchain (Linux under WSL2)" (Track A) | A-L1, A-L2, A-L3 | Linux build of 3190b5597, no patch. A-L1 dev fixtures; A-L2 as W; A-L3 offline entries only. | Section 4 tolerances | On main at 8d24fd057 (deviations.md item 38, v2/deviation-log.md row 37) | A-L1 to A-L3 reported and reviewed by research before any macOS leg runs |
| macOS | "A-ind (macOS arm64): independent host, cross-platform, same project team" | M-L1, M-L2, M-L3 | Unpatched build of 3190b5597 with macos-appleclang-release. Same input sets as A-L1, A-L2, A-L3. A needed patch makes every leg "not reproduced (platform patch needed)". | Cross-architecture tolerances (x64 to arm64), written down before any M-leg output | On main at cb74b0013 (item 39 / row 38, byte-checked) | Last step. Then custody after reproduction and the slot fills (X06 checklist XC-32, XC-20) |

Every step: zero paid, MIDI lane and holdout excluded (E43, E63), outputs in a new folder, the record read-only
(section 2). Steps are never pooled with the record or with each other.

## Owner route 2026-12-09 (deviation item 38 / row 37 on main at 8d24fd057)

The owner chose the post-run reproduction route. The PM relayed it verbatim on 2026-12-09: "reproduce the results
with linux on wsl on this machine for track a".

Research's reading (sent to the PM):

- Track A is now a Linux reproduction on the evidence PC under WSL2. It is a no-patch build of the frozen commit
  3190b5597 with the Linux GCC or Clang preset. It is the run that sections 4 and 7 below called Track B.
- Track B is retired as a separate track. Its legs become Track A legs.
- The tolerances of section 4 apply. They are fixed before any output and never changed after one is seen.
- Label: "same host, same commit, alternate OS and toolchain (Linux under WSL2)". It is never called an
  independent-host reproduction.
- The independent second-computer track (A-ind) stays not done.
- The lead builds the Linux binaries (old XC-18, now the build step of XC-17).
- The old Windows legs: A1 becomes the zero-cost "Windows recompute check (diagnostic)". The owner approved it,
  relayed verbatim by the PM on 2026-12-09: "Yes, diagnostic only (Recommended)". It runs after the window on the
  same machine and is never counted as a reproduction. A2 and A3 are dropped.
  *Superseded 2026-12-09 by "Order 2026-12-09" above: the diagnostic is now step W, run first and reported as the
  first reproduction step (same-host repeatability, never independent).*

Input set by leg (PM, 2026-12-09):

- A-L1: development fixtures only.
- A-L2: recompute from the stored outputs of the 40 RC1 offline entries, plus the RP-031 stages and the supplement
  blocks R-1 to R-6. The paid part is recomputed only after research's last evidence line has ended.
- A-L3: re-execution of the offline entries only.
- Excluded from every leg: the MIDI lane and the holdout (E43, E63; nothing in out/r6-holdout or its backup is opened).

Commands: the command list is kept in [trackA-commands.md](trackA-commands.md), written separately. This plan holds
no commands.

Deviation row: **on main** at 8d24fd057 (deviations.md item 38, v2/deviation-log.md row 37; byte-checked by research). Earlier status: pending. The PM sent it to the lead with the owner's time (about 20:28 EST, 2026-12-09); it is not
on main yet. The lead appends one dated row with the owner's words to the deviation record on main
(the `v2/deviation-log.md` row named in section 1, or the next `deviations.md` item if the lead files it there).
**Nothing in this plan runs before that row is on main.** Edit 1 of section 1 (freeze commit and record path in
reproduction-rules.md) is still needed before any output.

| Old leg | New leg | Status |
|---|---|---|
| B1, dev fixtures on Linux (section 4) | A-L1, dev fixtures on Linux (WSL2) | planned; waits for the row and the Linux build |
| B2, recompute from stored outputs on Linux | A-L2, recompute on Linux from the stored Windows outputs (40 offline entries, RP-031 stages, R-1 to R-6) | planned; after A-L1 is reported; paid part after research's last evidence line |
| B3, offline re-execution on Linux (optional) | A-L3, offline re-execution on Linux (offline entries only) | planned; after A-L2 |
| Linux build of 3190b5597, no patch (old XC-18) | build step of XC-17 (lead) | planned; a needed patch makes every leg "not reproduced (platform patch needed)" |
| A1, Windows recompute, frozen bin-root (section 3) | ~~"Windows recompute check (diagnostic)" (XC-19)~~ superseded 2026-12-09: step W, "same-host recomputation (Windows, same frozen binaries)" (XC-19) | first step; owner approved 20:34 EST, row on main at eaaf3d76d; the earlier "diagnostic only" status is superseded |
| A2, Windows offline re-execution | none | dropped |
| A3, Windows rebuilt binaries | none | dropped |
| Section 1 label "same host, frozen binaries, recomputation" and edit 2 (A3 leg) | the new label above, in the new deviation row | superseded |
| A-ind, independent second Windows host | A-ind (macOS arm64), legs M-L1 to M-L3 (superseded 2026-12-09, see "Order 2026-12-09") | third step; row on main at cb74b0013 |
| Track C (C1 done, C2 optional) | Track C | unchanged |

Superseded parts below are marked "Superseded 2026-12-09". They stay as the record.

Task: docs/lab/research-review.md, REV-13. "Independent reproduction track A, supported same-commit track B if
feasible, separate Track C; fail transparently and preserve original record."

This is a plan only. Nothing was built, run or opened under out/ to write it. It runs after the RC1 window closes
(keys end Sat 2026-12-12 23:59 EST). It spends no money. It never changes a run of record.

## 0. Fixed facts

- Freeze commit: `3190b5597e03c27e7654af6060f7b9c455e4675c`. Record commit 3b30d4a9b. Windows x64 only.
- Records: evidence-build.json (43dd397e...), freeze-env.json (0e65b221...), qt-listing.txt (3aa654f4...),
  bin-root-release-manifest.txt (commit cddd8b152; file sha256 f3557d99... of the LF bytes, Git blob 874881e3; 46 files).
- Build: Visual Studio 18 2026, MSBuild 18.11.1, MSVC 19.51.36260.0, Qt 6.11.1, Python 3.12.10 (-I),
  ucrtbase 10.0.26100.10248.
- T017 rebuild of the same commit: every version field matches, but 7 of 8 tool binaries have a different sha256.
  MSVC embeds paths and timestamps. The flags already include `/Brepro` (cmake/MidiGenesisCompilerFlags.cmake:28,
  50, 52), so the remaining causes are mainly the build path and other embedded data.
- Consequence: the frozen bin-root bytes are the only exact identity of what ran. A rebuild is "same source", not
  "same binary".
- The RC1 runs are exploratory (owner, 2026-12-09 12:05 EST). E43 and E63 are not_run / holdout_sealed.
- Rules in force: docs/lab/paper/v2/reproduction-rules.md (units, tolerances, the closed cause list, reporting).
  Deviation items 26-34 (docs/lab/paper/deviations.md) apply as written. Items 27, 28, 30 and 31 are pre-run looks
  that reproduction cannot undo; it only reports beside them.

## 1. Change to the rules this plan needs (before any reproduction output)

> Superseded 2026-12-09 in part: the Track A label and edit 2 are replaced by the owner route at the top. Edit 1
> still applies.

reproduction-plan.md defines Track A as an independent second Windows host. REV-13 asks first for a same-host
Track A on the frozen bytes. These are different claims, so:

- Track A below is labelled **"same host, frozen binaries, recomputation"**. It is never called an independent-host
  reproduction.
- The independent-host reproduction stays a later, separate item (A-ind). It needs a second Windows machine that
  does not exist yet.
- Two dated edits are needed before any reproduction build or run: (1) the one dated commit that adds the freeze
  commit and record path to reproduction-rules.md, as that file already requires; (2) a dated row in
  docs/lab/paper/v2/deviation-log.md that adds the same-host Track A label and the A3 rebuilt-binary leg. Both go
  through the PM for the owner's approval. This plan does not make them.

## 2. Common rules for every track

- **Original record is read-only.** Every run-of-record folder is an input only. Before and after each track,
  hash it against its own MANIFEST.sha256 and the songs' index.csv. Any change is a custody failure, reported at
  once to the PM, and the custody copy in MidiGenesis-out is the reference.
- **Separate outputs.** Reproduction writes only to a new folder per track and attempt (`repro/<track>/<utc>/`),
  pushed to MidiGenesis-out. This repository keeps paths and sha256 values only.
- **Zero paid.** No provider call in any track. Before and after each track: `spend-total` is unchanged, no new
  wire-log line exists, no key is in the environment, and the network-off defaults hold. Any new paid line voids
  the track and is reported.
- **Fixed before looking.** Tolerances, seeds, inputs and code are never changed after an output is seen.
  `input_drift` allows one rerun on the correct inputs. Nothing else is rerun to remove a mismatch.
- **Excluded fields** (named in each report): wall time, dates, start_utc, end_utc, wall_ms, durations, host name,
  run ids, process ids, absolute paths, binary sha256 in run manifests (A3 and B only; since 2026-12-09, the Linux
  legs A-L1 to A-L3).
- **Canonical JSON**: sorted keys, the run's own float formatting.
- **Holdout.** E43 and E63 were not run. They are reported as "not run in the record; nothing to reproduce". No
  track opens the holdout or its backup.
- **Labels** (reproduction-rules.md §4): reproduced / reproduced within tolerance / failed (with causes) / not
  reproduced (with reason). One report per track: `docs/lab/paper/v2/reproduction-<track>.md`.
- **Failures are findings.** Each mismatch lists the entry, the first differing value or event, and one cause from
  the closed list (float_order, library_unspecified, toolchain_version, input_drift, unexplained). The report is
  cited beside the affected entry. The run of record is never overwritten or re-graded.

## 3. Track A: same host, frozen bin-root bytes

> Superseded 2026-12-09: Track A is now the Linux track (section 4 legs, renamed A-L1 to A-L3). A1 below survives
> only as the "Windows recompute check (diagnostic)", approved by the owner, never counted as a reproduction. A2 and
> A3 are dropped. Superseded again 2026-12-09 ("Order 2026-12-09"): A1 is step W, the first reproduction step, with
> exact equality. The "diagnostic" label no longer applies.

### Inputs

- The frozen bin-root release folder, checked first against bin-root-release-manifest.txt (46 files, 0 extra,
  0 missing) and against evidence-build.json's binary_sha256 for the 8 tools. Use the custody copy from
  MidiGenesis-out if the on-disk folder fails.
- freeze-env.json compared field by field. qt-listing.txt recomputed and compared (C3).
- ucrtbase.dll version recorded. If it is not 10.0.26100.10248, the §2a statistics rule applies (below).
- The stored run-of-record folders, the X38 regenerated corpus that E13 and E56-E58 read, the RP-031 and paid
  supplement outputs (wire logs, plans, songs, run records), all from the custody copy and checked by sha256.
- The comparison tool: MG-823 `evidence.py reproduce` from the frozen commit, with its declared tolerance classes.

### Legs

- **A1, recompute from stored outputs.** Re-derive every reported number from the stored raw outputs with the
  frozen mg_evidence: per-entry statistics, Holm families (MG-820 claim table), tables (MG-821), the E39
  specification curve and the E26 bundle census. Paid outputs are recomputed only (section 6).
- **A2, offline re-execution.** Re-run each offline entry with the frozen binaries, the frozen inputs and the
  record's seeds into the new folder. All 40 run entries are offline and deterministic, so their outputs must match.
  E46 runs in a quiet window, as in the record.
- **A3, rebuilt binaries (optional, informative).** Run A2 with the T017 rebuild (`...-rebuild-1`, same source,
  7 of 8 binaries differ). It shows whether only the binary bytes differ, not the behaviour. It is labelled
  "same host, same source, rebuilt binaries".

### Equality criteria per output type

| Output | A1 | A2 | A3 |
|---|---|---|---|
| Bin-root files vs manifest (precondition) | byte-equal, set-equal (46) | same | not applicable; the rebuild hashes are recorded |
| Input manifest hashes (entry, fixtures, plans, seeds) | byte-equal | byte-equal | byte-equal |
| Realised notes (`notes_sha256` / `identity_sha256`) per song, seed, arm, track | not regenerated | byte-equal | byte-equal |
| Stored SMF files (.mid) | sha256 re-checked against index.csv | byte-equal | byte-equal |
| Song index.csv rows (path, sha256) | set-equal | set-equal | set-equal |
| raw.json (E39 sources) | byte-equal | byte-equal | byte-equal |
| result.json: outcome category, estimate sign, units counted, not_run / not_estimable reasons | equal (canonical) | equal | equal |
| result.json: estimates, intervals, raw p | bit-equal on the record's ucrtbase; else §2a (4 ULP on erfc/exp/log/lgamma, 1e-12 relative on derived values, decisions identical) | same | same |
| Bootstrap and resampling draws | identical sequence | identical | identical |
| Holm rejection set per family, claim-table rows | set-equal / byte-equal | same | same |
| Tables and claim-table.md | byte-equal after excluded fields | same | same |
| E26 bundle content census | set-equal (path, sha256) | set-equal | set-equal |
| Journals and operator logs | not compared | ordered event list equal, timestamps excluded | same |
| E46 timings, other wall times | not compared | counts of cells, stages and iterations equal; timing values reported only, with the ratio to the record | same |
| Run manifests' binary sha256 | equal to the record | equal to the record | differ by design; recorded, not a mismatch |

### What counts as a failure

- Any byte-equal or set-equal row that differs: a mismatch. On the same host and same bytes the only expected cause
  is none. A mismatch here is `unexplained` unless an input hash differs (`input_drift`) or the ucrtbase version
  changed and the value is within §2a (`float_order`, with a note).
- A2 output that differs from the record while A1 matches points at nondeterminism in the run path. It is reported
  per entry as failed, with the first differing event.
- A3 differences that A2 does not show are reported as a build finding for the byte-reproducible build item (F27 notes; no MG id yet), not as a failure of the record.

### Time and cost

- A1: about 0.5 day of host time, plus 0.5 day of research checking.
- A2: about the summed wall time of the runs of record (from their manifests), times 1.0 to 1.5. The quiet-window
  rule for E46, E41 and E49 applies again. Research checking: about 1 day.
- A3: the same as A2 again, run only if the host is free.
- Paid cost: 0 USD.

## 4. Track B: Linux, same commit, no platform patches

> Superseded 2026-12-09 as a name only: this is now Track A. B1, B2 and B3 are A-L1, A-L2 and A-L3. The inputs,
> tolerances and failure rules below stay in force as written. The lead builds. A-L1's Windows reference side (the
> frozen Windows binaries on the same dev fixtures) stays a zero-cost side step with no record data.

### Inputs

- A Linux build of 3190b5597 with the GCC or Clang preset, with no patch of any kind. The distribution, kernel,
  compiler, standard library and Qt versions are named in the report. WSL2 on the evidence PC is allowed but is
  labelled "not an independent host". Linux CI 48393647073 passed on this commit; that is a precondition, not Track B.
- B1: development fixtures only (the CI fixture set).
- B2: the same stored outputs as A1, from the custody copy, checked by sha256.
- B3 (optional, after B2): the frozen registered offline inputs and seeds. Allowed only because the Windows record
  now exists (reproduction-plan.md, Track B item 3).

### Legs

- **B1, dev fixtures.** Run the offline analyses and engine on dev fixtures on Linux. Compare with the frozen Windows
  binaries run on the same dev fixtures (a zero-cost Track A side step). This tests the platform before any record
  data is touched.
- **B2, recompute from stored outputs.** Recompute every A1 number on Linux from the Windows stored outputs.
- **B3, offline re-execution.** Re-run the offline entries on Linux. Report per entry.

### Equality criteria per output type (reproduction-rules.md §1, §2, §2a)

| Output | B1 / B3 | B2 |
|---|---|---|
| Input manifest hashes | byte-equal | byte-equal |
| Realised notes (`notes_sha256` / `identity_sha256`) | byte-equal | not regenerated |
| SMF files | reported only; a writer difference is a finding, not a failure, if the note hashes match | sha256 re-check only |
| raw.json | units, rows and statuses equal; values within the metric tolerances | same |
| Integer counts, labels, flags, ids | exact | exact |
| Ratios and shares in [0, 1] | absolute 1e-9 | absolute 1e-9 |
| Log- or exp-based values, fits | absolute 1e-7 | absolute 1e-7 |
| Correlations, Spearman rho | absolute 1e-9 | absolute 1e-9 |
| erfc, exp, log, lgamma in the statistics module | 4 ULP | 4 ULP |
| Derived statistics (normal-approximation p, prob_positive, BCa) | 1e-12 relative, and within 10x the largest input tolerance | same |
| Resampling draws (module's own generator) | identical sequence | identical sequence |
| Outcome category, estimate sign, Holm rejections, interval-vs-margin verdicts | identical | identical |
| Song index and E26 census | set-equal on (path, note hash); SMF bytes reported only | set-equal on (path, sha256) |
| audio.* metrics, E46 timings | out of scope, reported as such | out of scope |

### What counts as a failure

- The build needs any patch: Track B is "not reproduced (platform patch needed)" for every entry. No patched build
  is run.
- A value outside its tolerance, or any difference in notes, counts, categories, signs or decisions: a mismatch.
  `float_order` within 10x tolerance passes with a note. `library_unspecified` (for example equal-key order after
  `std::sort`, unordered-container order) is "not reproduced (library_unspecified)", with the call named and shown
  on a scratch copy. Anything else is `unexplained` and fails the entry.
- B1 failures are reported before B2 starts, and B2 still runs. The Linux run is never pooled with the record or
  with Track A.

### Time and cost

- Build: about 1-2 h. B1: about 2 h. B2: about 0.5 day. B3: about the summed record wall time times 1.0 to 2.0.
  Research checking: about 1-1.5 days.
- Paid cost: 0 USD.

## 5. Track C: the pre-freeze equivalence evidence

Track C is not a reproduction of any result. It is the record that the Round 7 C++ experiment code equals the old
Python on development, synthetic, planted and intermediate inputs (MG-930..MG-949, MG-962 report,
docs/lab/engineering/rounds/round7/equivalence-report.md). Deviation item 26 lists its open items.

### Inputs

- The equivalence report and its logs, with their sha256 values.
- The r7_equiv_* and research.r7_runner_slim results in gate MG-963/20261209T200610Z on 3190b5597 (manifest
  fc1c9791..., test-release ee46abe2...).
- Deviation item 26: the closed D items and the open ones (D2, D3, D5, D7, D8, D10, D14, D16, D17, D18, D20, D21,
  D22).
- The E06/E29 runner_slim serial comparison (88f7998ee, run folders identical).

### Steps

- **C1, re-verify.** Recompute the sha256 values of the report, the gate manifest and the logs. Confirm each
  equivalence test passed on the freeze commit. No new run.
- **C2, post-record closure (optional, labelled post hoc).** D5, D20 and D22 waited for the regenerated corpus, and
  D21 was declined before the freeze. After the runs of record, the old Python (from git history at 3190b5597's
  parent chain) and the frozen C++ can be compared on that stored corpus. It is labelled "post-run equivalence
  check" and cannot change any entry.

### Equality criteria

| Output | Criterion |
|---|---|
| Report, gate manifest and log hashes | byte-equal to the recorded values |
| Test verdicts in the gate | set-equal to the passed set the record names |
| C2: notes hashes, raw.json, result.json fields | byte-equal / identical (reproduction-rules.md §1, column C) |
| C2: statistics | bit-equal on the record's ucrtbase |

### What counts as a failure

- A hash that differs in C1 is a custody finding, reported to the PM.
- A C2 field that differs is a finding against the affected entry, disclosed beside its result. The entry is not
  re-graded and the record is not changed. An open D item that stays open remains a deviation under condition 8.

### Time and cost

- C1: about 2 h. C2: about 0.5-1 day.
- Paid cost: 0 USD.

## 6. What cannot be reproduced

> Note 2026-12-09: on the Linux legs, "realised again with the frozen binaries" below means the Linux build of
> 3190b5597, under the section 4 tolerances.

- **Paid model calls** (RP-031 and the paid supplement, X38 reruns). Model output is not deterministic, and a new
  call would cost money. They are **recompute-only**: from the stored wire logs, plans and songs.
  - Cost: summed USD and token counts from the wire log equal the recorded totals exactly (decimal string).
  - Provenance (C2 of the readiness note): every wire-log line names the pinned model id, `--effort medium` and
    `--timeout 600`. Set-equal against the pin.
  - Validity and adherence: each stored plan is parsed, compiled and realised again with the frozen binaries. Note
    hashes and SMF bytes must equal the stored songs. The adherence verdicts (E63 attribute rule) must be identical.
  - Item 34 admission decisions (arm C room checks, stage 2 n): recomputed from the logged costs; must be identical.
- **Timing** (E46 and every wall time): reported, never compared numerically.
- **Holdout entries** E43 and E63: not run in the record.
- **E32 part 2**: declared not run (item 29).
- **The pre-run looks** (items 27, 28, 30, 31) and the seed overlap of D16: reproduction cannot remove them. They
  stay disclosed beside the results.
- **Binary identity after a rebuild**: not possible on this commit (T017). Only the frozen bytes are exact.
- **An independent second Windows host** (A-ind): not available now. It is listed as not done. (Superseded
  2026-12-09: A-ind is now the macOS arm64 step, "Order 2026-12-09".)

## 7. Order and owners

> Superseded 2026-12-09: new order. (1) The lead appends the deviation row on main. (2) Research hashes the record
> folders, then C1. (3) The lead builds 3190b5597 on Linux under WSL2 with no patch and runs A-L1, A-L2, A-L3.
> (4) The lead runs the Windows diagnostic (approved). (5) Research compares under section 4 and writes
> `v2/reproduction-A.md`, then hashes the record folders again.
> Superseded again 2026-12-09 by "Order 2026-12-09" at the top: W first (reviewed by research), then the Linux legs,
> then the macOS legs M-L1 to M-L3. The Linux build may come earlier, outside the quiet window and E13/E26.

1. PM: approves the two dated rule edits of section 1 through the owner. Schedules tracks after Sat 2026-12-12
   23:59 EST, when no run of record is in progress.
2. Research: hashes the record folders (section 2), then C1.
3. Lead (Windows operator): A1, then A2 in quiet windows, then A3 if the host is free.
4. Linux session: B1, B2, then B3 if scheduled.
5. Research: compares each track under the fixed rules and writes the three reports. Hashes the record folders again
   at the end.

## 8. What the Round 8 byte-reproducible build (the byte-reproducible build item (F27 notes; no MG id yet)) would add

- Today `/Brepro` is set, but 7 of 8 binaries still differ on a rebuild. the byte-reproducible build item (F27 notes; no MG id yet) would need to remove the remaining
  causes: build-path embedding (for example `/pathmap` or `/d1trimfile`, and PDB path handling), timestamps in
  resources and version data, and any generated file that carries a date or path.
- (A3 is dropped since 2026-12-09.) With it, A3 would become byte-equal on the binaries, not only on the outputs. A rebuild from source would then
  prove the same binary, and custody would not rest on one stored folder.
- A-ind (a second Windows host) could then start from source and still check binary identity against the record.
  (Since 2026-12-09 A-ind is macOS arm64, so this point applies only to a future second Windows host.)
- It would not make Track B (since 2026-12-09, the Linux Track A) byte-equal. Linux uses a different compiler and libraries, so the tolerances stay.
- It applies to builds after Round 8. It cannot make the 3190b5597 bytes reproducible after the fact. The RC1 record
  keeps its stored bin-root as the identity.
- Acceptance proposed to engineering: two clean builds of one commit from two different folders on one host give
  byte-equal sha256 for every file of the release folder manifest, and a CI check compares them.
