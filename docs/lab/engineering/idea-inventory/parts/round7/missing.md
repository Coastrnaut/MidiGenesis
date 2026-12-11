# Round 7 idea inventory: missing and partly-done items

Scope: every file in docs/lab/engineering/rounds/round7/ (54 files, read in full at 58868b246). Rows are in
[ideas.tsv](ideas.tsv) and per-file counts in [coverage.tsv](coverage.tsv). Of 478 ideas: 229 ledgered, 167 implemented,
41 partly done, 34 missing, 7 rejected or superseded. Almost all Round 7 features (MG-898..MG-993) passed, and the Linux
chores C45-C48 landed. What is left is mostly residue: Python that was meant to shrink, deferred equivalence checks, and
the research product ideas from the RP-177 backlog, which were never scheduled.

Each line gives the idea id, then m (missing) or p (partly done), then why it matters.

## 1. Product ideas from the RP-177 backlog (never scheduled)

- IDEA-2007 p. OPP-01 minimal conflict sets for infeasible constraints. MG-1062 covers only conflict provenance, so a user still cannot see which constraints clash.
- IDEA-2008 m. OPP-02 harmony-relative abstract theme melody. It is the second-ranked opportunity and has no id.
- IDEA-2009 p. OPP-03/A-06 motif development plans across sections and album tracks. The motif work in MG-1062/1070/1071 does not plan similarity bands.
- IDEA-2010 m. OPP-04 measure-then-claim contract for role results and critic diffs. Claims are still not checked against measurements.
- IDEA-2011 m. OPP-05 held-out audit metrics kept out of optimising loops. Without it, a loop can game its own metrics.
- IDEA-2012 m. OPP-06 phrase and section structure by minimum description length.
- IDEA-2013 p. OPP-07 set-versus-set comparison that states n and MDE. It exists for experiments only, not in the product.
- IDEA-2014 p. OPP-08 note-level authorship ledger in the export. Only provenance badges exist (MG-471).
- IDEA-2015 m. OPP-24 verifier-gated Qwen-to-Claude cascade. It needs an owner decision because of the no-silent-switch rule.
- IDEA-2020 m. D-03 a declared and measured effect for every steering control.
- IDEA-2016, IDEA-2017, IDEA-2018 m. These are Round 6 chores (wizard sliders with no effect, calibration held-out leak, prompt-kit keyword list). No commit or id traces them, so it is unclear whether they were done.

## 2. Experiment Python that was meant to shrink

- IDEA-2083 p. The wrappers are thin, but run_experiment.py (1,315 lines), evidence.py (1,868) and studio.py (1,482) are still far above the ~600/900/1,550 targets.
- IDEA-2890 p. MG-965 passed, but smf.py and the 3,846-line validity.py are still on disk. MG-1082 (pending) holds the deletions.
- IDEA-2928 m. stats.py (2,366 lines) is still the parity oracle. Deleting it needs its own owner decision.
- IDEA-2178, IDEA-2338, IDEA-2355 p. corpus.py stays in the E04/E07/E13/E44/E48/E57/E63 step lists because there is no C++ corpus selection command.
- IDEA-2190 p. The E15 endpoint poller is still in the Python runner.
- IDEA-2214 p. The studio.py client is a named exemption until it forwards to `mg_evidence op studio` (MG-1084, pending).
- IDEA-2160 p. The equivalence harnesses are Python (entry_m3.py and others). Converting them is pending.
- IDEA-2517, IDEA-2519 p. Two entry tests still import smf.py, so smf.py cannot be deleted. Old harnesses are only partly removed.
- IDEA-2082 p. The shared helpers landed (MG-909), but the eight variants of `realise` are not unified.
- IDEA-2081 p. The generated cli.md and its C++ generator still credit evidence.py (src/cli/studio/studio_cli_reference.cpp:24).

## 3. Equivalence checks deferred or never run

- IDEA-2177 m. E04 (D2): the full 672-case hand run.
- IDEA-2468 m. E13 (D5): the census check on the regenerated corpus.
- IDEA-2204 p. E32 (D10): the product routes are missing, so the real D run is unproven.
- IDEA-2334 m. E44 (D14): no 480-row case on the new side.
- IDEA-2342 p. E50 (D17): the full S run was done once by hand, outside CTest.
- IDEA-2347 m. E51 (D18): the named defect passages and the kappa edge cases have no test.
- IDEA-2352 m. E56/E58 (D20/D22): the class I comparison waits for X38.
- IDEA-2356 m. E57: the class I comparison of realisation intermediates was never recorded.
- IDEA-2327 p. E42: no new-side real D run.
- IDEA-2337 p. E48: the stored arm was never compared.
- IDEA-2330 p. E43/E44: the void branches are asserted only by the oracle tests.
- IDEA-2349 p. E52: the helper unit assertions have no C++ counterpart.
- IDEA-2324 p. D11: no single test counts the 8 of 17 representable primaries.
- IDEA-2161 p. attempts.jsonl is never compared, and stats_calls are missing for some entries.
- IDEA-2314 p. The no-release-binaries path is ported but never run (E36/E41/E46).
- IDEA-2473 p. E17 (D8): the record is not compared with `lab seam-table`.
- IDEA-2192 p. E15 (D7): the reading of the four C22 keys is only partly ported.
- IDEA-2186 p. The legacy CLI outputs are not hashed in the call listing.
- IDEA-2188 p. The E13 paper figures depend on a research file.
- IDEA-2206 p. E07 reader differences: no research sign-off.
- IDEA-2491 m. Research has not confirmed the input classes that differ from the logs.

## 4. Duplicated C++ and test scope

- IDEA-2195 m. e17.cpp re-implements seam logic that already exists in src/analysis/seam_table.cpp. It is a merge candidate.
- IDEA-2200 m. e31.cpp has its own raw table, not shared with the M1 helpers.
- IDEA-2201 m. There is no `studio album links` command, so E31 stays not_estimable.
- IDEA-2216 m. evidence.r7_transcript now compares two C++ verifiers. Rescope it or document it.

## 5. Reliability and performance

- IDEA-2193 m. The `toolsafety fuzz` stack overflow on the canary copy was never rechecked on a gate build.
- IDEA-2191 p. The poller self-test flake (missed bound-only sockets under load) was not chased.
- IDEA-2185 m. The runner refuses a null MDE, so one-history dev runs cannot show overrides.
- IDEA-2219 p. The new runner is 2.5-2.7 times slower. This is backlog W02 only, with no MG id.
- IDEA-2934 p. There is no measured timing table, because MG-786 is still pending.

## 6. Linux and Track B

- IDEA-2021 p, IDEA-2024 m. The Track B runbook exists, but no Track B run or reproduction-B report does.
- IDEA-2957 m. The WSL trial was not rerun after C45-C48.
- IDEA-2943 p. Risk R8 (sort ties across standard libraries): the reserved fix ids were never used and no tie fix is on record.
- IDEA-2063 p. The core.metric_baseline 1-ulp Linux difference has no test-side tolerance and no confirmed fix.
- IDEA-2064 p. The GCC -Wmissing-field-initializers warning is suppressed, not fixed (cmake/MidiGenesisCompilerFlags.cmake:65).
- IDEA-2039 m. midigenesis_ws has no key store off Windows. The MG-989 Secret Service store cannot be reached from the CLI host.
- IDEA-2058 p. The journey record /home/ path leak was only marked "verify after C45".
- IDEA-2066 m. Script provenance hashes were taken over CRLF bytes, and no rule makes later comparisons hash LF bytes.
- IDEA-2067 p. The CRLF-based paper evidence hashes depend on a Track B run that has not happened.

## 7. Records, wording and small tooling

- IDEA-2503 m. The header comments of the O4/O6 tests are swapped (tests/evidence/registry/selfcheck.cmake, transcript.cmake).
- IDEA-2502 m. The runbook "replay ends replayed" wording is wrong for runner sessions.
- IDEA-2504 m. The MG-910/911 acceptance text names tests that were folded into others.
- IDEA-2506 p. MG-961's declared difference has no table row with its merge commit.
- IDEA-2490 m. A note in the E04 log contradicts the 2026-12-08 section.
- IDEA-2638 m. The Round 7 records still count under Round 6. Re-homing them is optional and was never done.
- IDEA-2003 m. mg_ledger has no predecessor-edit option, so a dependency fix needs a new amendment id.
- IDEA-2096 m. No governance test enforces that corpus_sources.json has a single reader.
- IDEA-2095 p. It is not confirmed that every result shows paired_test's method choice (Wilcoxon or sign fallback).
