# H1 staging: dry-run checklist for EL and RT (before the owner's word)

**Status: staged.** Doc-only, 2026-12-10 (EST), outcome-blind. Companion to `h1-staging/h1-runbook.md` (step numbers
below refer to it). Every dry run uses fixtures or the current pre-lock commit only: no RC1 request-record content is
read, the extraction script never runs on real data, no paid call, no build, no seed is drawn, no path containing
"holdout" is listed. Each item's record goes in `h1-record/dry-run/` (staging default) with the actor's name in its
first line. The PM checks every item is done before step 1 (runbook precondition P5).

## EL

| # | Dry run | Done looks like |
|---|---|---|
| E1 | Manifest script on a fixture folder: a few small files with known file times on both sides of a test T_cut, in two directories, plus one file at exactly T_cut | Output lists every file with time < T_cut and none at or after it; sorted by path; sha256 per file correct; two runs byte-equal; the script holds no hand-picked path or exclusion list; record `el-e1-manifest-fixture.md` with script path, commit, sha256 and the fixture's expected vs actual |
| E2 | File-time source (N-c) on a fixture git repository: add files in commits with known times, then make a fresh clone | Record `el-e2-time-source.md` shows the clone's filesystem times are the checkout time (so they cannot be used) and that the declared source (staging default: committer time of the commit that first added the path) gives the known times; the same source is coded in the manifest script |
| E3 | Extraction script on a synthetic fixture of request records (made-up values, including records with extra fields such as status, lane, arm and Q, and records without an effort field) | Reads only `output_tokens`, `latency_ms` and `effort`; publishes only n, p50/p90/p99 of the first two and the count per effort value with "absent" counted; the n = 0 case gives the fallback (output 3000, latency p99 120,000 ms); record `el-e3-extraction-fixture.md` states the run was fixture-only and gives the script's sha256 |
| E4 | Roots record format: draft the record's layout with fake lane names | Classes (a)-(d) in order; every directory per lane listed with counts (N-b); a resolution sentence for a lane with more than one directory; one `Lock value:` line; a byte-for-byte copy of that line into a scratch copy of the lock block diffs as exactly one changed line |
| E5 | Roots inputs readable without content: list the RC1 lanes from the 7A key mapping and each key's lane log, and locate each lane's branch and record directory from lane records only | Record `el-e5-lane-list.md`: lane names, branches and directories only, no record content; any lane whose directory cannot be found this way is flagged now (it would stop step 3) |
| E6 | Model-id read rehearsal: open the provider's models overview, save the raw bytes, hash, note EST time and where the newest Opus id appears | Record `el-e6-model-page.md`: the saving method keeps raw bytes (re-hashing the saved file twice gives the same value); the place on the page to read is stated; the rehearsal page is not used for the lock |

## RT

| # | Dry run | Done looks like |
|---|---|---|
| R1 | Roots-completeness procedure (step 4a) on a fixture with planted faults: a lane with no class, a lane in two classes, a file outside its class's root, a file with time at T_cut | Each planted fault found with the right count; the clean fixture gives PASS with all three counts 0; record `rt-r1-roots-fixture.md` names the file-time source used, equal to EL's E2 |
| R2 | Manifest-script check (step 4b) on E1's fixture with one planted skipped file and one planted extra file | Both found by RT's own listing; the clean run matches E1's output path for path and hash |
| R3 | H1 hash procedure (runbook 8b) on the current pre-lock commit | Prints 0 CR lines, 1 Appendix Z line, 135,481 bytes and `66d1fc940532b7a9045b173ea8f155d199cbb349198bcf4a4fabf37e95508b08`; RT uses its own commands, not research's |
| R4 | Lock-fill diff check on a scratch filled copy (fake values, never committed) | Diff against the pre-lock blob above Appendix Z = exactly the 23 lock-block lines; `⟨LOCK⟩` count 0 inside the lock block and 22 elsewhere (46 before) |
| R5 | Rule-file and owner-words recompute at the current HEAD | The six q9-q11 sha256 values equal `b178/h1-lock-values-v2.md` rows 12-17; the five lines of `b136-h1-literals.md` beginning `OS-5 =` .. `OS-9 =` are found once each; the last commit touching b136 is `0da9bbdac93c5c72815257733042b18239bcd638` (or the change is reported) |
| R6 | Seed checks with a test seed (never the real one): hash the 32 raw bytes, hash a hex rendering of the same bytes, decode the hex to bytes and hash again | Raw and decoded hashes equal; the hex-text hash differs and RT's check marks it FAIL (b194-N2); a seed log with two draw entries is marked void (b194-N3) |
| R7 | Grammar check procedure (step 4c) on the staged `h1-staging/grammar.md` | RT's checklist covers: input log and exposure note, each rule traced to §4, the F16 table or the originality rules, no added hard requirement, the test vector recomputed (seed of 32 zero bytes, k = 1: P1, 112, B, minor, dark), open items O-1..O-3. A FAIL now (O-1 is open) is expected and sent to research |
| R8 | Git-author list for the H1 record (b194-N1) at the current HEAD | Every commit touching `b105/part-1-design-v*.md` from v6 on, with id, author, committer and whether it is on the first-parent line of research/paper; the shared-identity limit noted |
| R9 | ST start message check: the PM's template in runbook step 1a | RT recomputes the template's sha256 (`4a1c4e66c325961e1190b6203bba990c2c145269025e58157622edd7624726c3` over its 3 lines, each ending LF) and confirms it holds only the design path, the §22 section list and the two comparison paths |

## Not dry-run (by design)

- The seed draw (step 2): any run of the command by the PM that creates random bytes is a draw, so the PM never
  rehearses it. If a syntax check is wanted, RT runs a copy with the `GetBytes` part removed (32 zero bytes) on a
  scratch path of its own and records the printed line in `rt-r6-seed-checks.md`; the zero-byte sha256 is
  `66687aadf862bd776c8fc18b8e9f8e20089714856ee233b3902a591d0d5f2925`.
- The extraction script on the real manifest (its hash must be in H1 before it runs).
- The ST review and the custodian start (real sessions only).
