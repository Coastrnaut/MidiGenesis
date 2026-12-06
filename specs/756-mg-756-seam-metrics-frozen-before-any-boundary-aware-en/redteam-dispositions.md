# MG-756 red-team dispositions

Findings: research blind red team, `out/mg756-redteam/findings.md` on the research/paper worktree (2026-12-06).
Rulings: `docs/lab/paper/v2/deviation-log.md` pre-run notes and `docs/lab/eng-support/redteam-verification.md` on
research/paper (commits 36c7e6b1 and abb8da63). Branch: `fix/mg-756-757-redteam`.

Fix commits:

- 5b1a46e55: seam code and core tests (B3, M4, M5, m1, m2, m6, behaviour freeze half of B4).
- 727e9f36e: governance check (B4 code freeze, M1, M7, M8).
- 3e89aee32: regenerated metric catalog, registry JSON, metric-validity table and registry-report goldens.
- 4c120fd61: contract deviation 1 and spec updates (B4 record, M2, m3, m4, m5, m7; contract text for B3, M4, m1, m2,
  m6).

Every contract change is deviation 1 of `seam-metrics.frozen.json` (old 59752071..., new 0b3d19f9...), recorded at
2026-12-06T08:17:00Z, before MG-760 and MG-766 started.

| id | finding (short) | disposition | where / acceptance |
|---|---|---|---|
| B1 | E17 primary not computable as registered: 10 of 24 songs and 25 of 93 boundaries have a cadence value | deferred: MG-785 (E17 runner) | Research ruling accepted (deviation log, E17 primary row): undefined boundary counts 0 and stays in the denominator, n = 24, definability check per arm, defined-only secondary, worst/best-case bounds. Acceptance (research): the runner recomputes the census (10 songs, 25 of 93 boundaries on the pre-MG-885 build) and refuses a p-value unless the rule is registered. MG-756 supplies the per-boundary `unknown` reasons the census needs. |
| B2 | binding consumer rule excludes all 24 songs because note ends are off the grid | fixed by MG-885 (onset-only quantisation guard in the MG-753 checker; seam deviation 2, owner-approved 2026-12-06; branch feat/mg-885-785-seam-chain) | Lead decision 2026-12-06, research E17 scope rule (onset-only, MG-874 v2 pre/1 snapping). Acceptance (research): a fixture with on-grid onsets and 230-tick note ends gets a documented scope; E17 reports eligible and separate counts per arm. The contract now states that off-grid note ends alone never put a song out of E17 scope. Any change MG-885 makes to `checkers_harmony.cpp` needs a seam deviation entry (code map). MG-885 result: the seam metrics run the checker with quantisation guard version 2 (onsets only after the pre/1 snap); `core.r6_seam_metrics` shows 24 of 24 R6-004 songs `diagnostic_unquantised` under the version 1 guard and 0 under version 2; seam reports state `cadence_quantisation_guard`; legacy `analyze --all` goldens regenerated. |
| B3 | registry counted PC and DC as cadences; E17 means PAC, IAC, HC | fixed: 5b1a46e55, 4c120fd61 | `seamCadenceCounts` (PAC, IAC, HC = 1; PC, DC, none = 0); registry `seam.cadence_at_boundary` version 2; per-boundary `cadence_subtype` stays in the report and `analyze --all` (checked by `cli.r6_seam_metrics_in_analyze`). E17 reads the subtype, never the registry song value (research ruling). Test: the four-boundary fixture gives DC 0, PC 0, HC 1, IAC 1 and registry song value 0.5 (`core.r6_seam_metrics`). |
| B4 | freeze hashed only the Markdown file, not the measure | fixed: 727e9f36e, 5b1a46e55, 4c120fd61 | Deviation 1 holds a code map of the 9 files of the measure (seam code, header, metric_families.h, melody line in metric_interval.cpp, isPitched in metric_pitch.cpp, MG-753 checker .cpp/.h, MG-736 key estimator .cpp/.h; sha256 with CR removed) and `fixture_reports_sha256` (report bytes of the worked example, the four-boundary fixture and the cap fixture), recomputed by `core.r6_seam_metrics`. `governance.r6_seam_contract_frozen` fails on any code change; a planted one-line change in each of the 9 files is a self-test. Theory v1 is stated (m1). Not chosen: golden bytes over the 24 R6-004 songs, because they move with every generator change (MG-760 itself) and would not isolate the measure. |
| M1 | held-out guard too narrow (5 patterns, generators only, 1 self-test) | fixed: 727e9f36e | Scan: src/generators, include/midigenesis/generators, src/mgl, include/midigenesis/mgl for 16 patterns (seam functions and ids, `"seam."` filter, `"seam"` family, `checkCadences`, `checkers_harmony.h`, `classifyCadence`, `computeAllMetrics`, `computeFamilyMetrics`, `computeExtendedMetrics`, `registryReport` and the registry headers); src/cli for the seam and checker patterns with an exact-count allow list (analyze --all in main.cpp, `studio theory check`). One planted self-test per pattern, plus prefix filter, compiler, CLI generation command and over-count cases. One allowed engine-set hit, with reason: `src/mgl/harmony.cpp` `classifyCadence` (MGL lint on declared romans, not the realised checker). |
| M2 | engines not blind: MG-760 places closing tones and long final notes | fixed: 4c120fd61 | Contract section "Labels for the boundary-aware arms": `seam.closing_tonic` and `seam.closing_long_note` are by_construction for the MG-760 arm, never evidence, not E17 metrics (matches the research E17 secondaries note); registry direction text carries the label. Key estimator: recorded, not forbidden; the governance log records engine/compiler use of `estimateKey` (none at the freeze). |
| M3 | seam metrics are optimisation targets (MG-758/763/768) and E29 held-out guards | deferred: MG-787 (E29 runner) and MG-758 | Research ruling (deviation log, E29 row): ids the L, R and G arms read are dropped from the guard report; the disjointness CTest (a `seam.*` id in both the loop objective set and the E29 guard set fails) belongs to MG-758, which defines the loop objective set. |
| M4 | no onset tolerance and no note identity; humanisation moves onsets | fixed (MG-756 part): 5b1a46e55, 4c120fd61; runner part deferred: MG-785 | Lead decision (a), research pre-run note: E17 scores the unhumanised realisation. The report states `scored_notes` (per track: pitch-sequence identity sha256 and note-list sha256; song hashes; schema `mg.seam_report/2`). Test: a moved copy keeps every identity hash and changes every note-list hash. The manifest assertion (humanize off, groove 0, hashes recorded, refuse otherwise) is MG-785's. |
| M5 | tests cannot catch a wrong implementation | fixed: 5b1a46e55 | Four-boundary table with zeros, DC, PC, HC, IAC, a 16-semitone jump and mixed defined/undefined boundaries; >12 cap (raw 24, value 1); `no_melody_after`, `no_harmony_after`, `silent_both`, `no_harmony_before`; section tie-breaks; boundary count from start bars (independent of `barToTick`). Mutation self-tests: always-1, always-0, first-boundary-only and undefined-as-0 reports each fail the table. |
| M6 | pitch jump saturates; secondaries without unit or direction | deferred: MG-785 (E17 runner) | Research ruling (deviation log, E17 secondaries row): raw semitones, signed density step, two-sided, Holm-adjusted. The report already gives the per-boundary raw pitch jump in semitones and the song `raw`; no code change in MG-756. |
| M7 | freeze-order check trusts a self-reported, possibly missing or non-UTC start time | fixed: 727e9f36e | A started.json without `started_utc`, an unparsable or non-UTC value fails; `recorded_utc` must be UTC; with a full git history the commit that added started.json must be after the freeze (shallow clones log that the cross-check is not possible). Self-tests for missing, NOTFOUND, non-UTC, unparsable, before and after. |
| M8 | deviation entries self-approvable, chain not verified | fixed: 727e9f36e | The whole chain is verified (entry 0's old = frozen hash, entry k's old = entry k-1's new); every entry needs date, recorded_utc, reason, old, new and an e17_reference naming an existing file under docs/lab/; an entry recorded after an engine started needs `approved_by` "owner ...". Self-tests for each. |
| m1 | theory version not stated | fixed: 5b1a46e55, 4c120fd61 | `cadence_theory` "v1" in the report and contract; a move to v2 (MG-874) changes the checker code and so needs a deviation entry. |
| m2 | a `checkCadences` error reported as `no_key` | fixed: 5b1a46e55 | reason `cadence_checker_error`; listed in the contract. |
| m3 | last note before has no distance limit; pickups lower closing metrics | rejected (stated limit) | Changing the definition would move a frozen descriptor that E17 does not use (closing metrics are not E17 metrics and are by_construction for MG-760). Stated in the contract's "Known limits". |
| m4 | sustained notes count in both continuity windows | rejected (stated limit) | Intended by the definition (a held chord is continuity). Stated in "Known limits". |
| m5 | density counts every chord note and drum hit | rejected (stated limit) | Intended (density of the whole texture); E17 reports it as a two-sided secondary that moves no claim. Stated in "Known limits". |
| m6 | target bands 0..0.6 have no source | fixed: 5b1a46e55 | Pitch jump and density step bands are now 0..1 (no band); the contract says no seam metric has a target band. |
| m7 | one global notes_only key; modulation not tracked | rejected (stated limit) | A per-section key would change the frozen measure and the MG-753 checker input; stated in "Known limits". |

## Correction: deviation 1 was recorded after MG-760 started (research condition C4, research/paper 98a24ddb)

Deviation 1 (recorded_utc 2026-12-06T08:17:00Z) came after MG-760 started (specs/760-*/started.json on the slot-4
branch feat/mg-739-760-diag-boundary, started_utc 2026-12-06T06:25:12Z, commit fe8005cbc). The earlier text in
deviation 1's `approved_by` and in commit 4c120fd61's message ("recorded before MG-760 and MG-766 started") was wrong:
this branch did not contain MG-760's started.json, so the check could not see the start. `approved_by` now says that
owner approval is pending through the PM and claims none. Because its text does not start with "owner",
`governance.r6_seam_contract_frozen` fails once MG-760's started.json reaches the same tree, and stays failing until
the owner's approval is recorded. A self-test runs the real freeze record against MG-760's start time and requires
this failure.

No deviation-1 change was chosen by looking at MG-760 output. Evidence:

- MG-760's code is on feat/mg-739-760-diag-boundary only. `git branch --contains fe8005cbc` lists only that branch.
  `specs/760-*` does not exist on fix/mg-756-757-redteam, and no MG-760 commit is in its history.
- Every seam report produced during the fix came from this branch's own engines (main at 51b9b2861, plus main merged
  in at 2e8eb1825; neither holds MG-760 code). The commands that produced one:
  - `ctest -R core.r6_seam_metrics`: the hand-built fixtures (worked example, the four-boundary fixture, the cap,
    edge and tie-break fixtures) and the 24 R6-004 songs, loaded by the test's own loader.
  - `ctest -R cli.r6_seam_metrics_in_analyze`: main-03.mgl compiled with `midigenesis mgl compile --seed 1`.
  - `midigenesis analyze --all` on tests/fixtures/musicxml/tempo_key_changes.mgproj and
    tests/fixtures/r6_export/planted.mgproj, to regenerate the goldens.
  - `cli.r6_studio_analyze_seeds` with -DUPDATE=1 on its pop.mgl (seeds 1..5).
  - `ctest` runs of the governance, docs, cli.analyze* and seam tests: 253 tests, same inputs.
- None of these commands read or produced a seam report of an MG-760 (boundary-aware) song. The rule choices in
  deviation 1 come from the red-team findings and the research rulings (deviation log rows of 2026-12-06), not from
  any engine output.
