# MG-859 (R6-284) parity: goldens, re-pin cause and the lab binary drop

Revision of the comparison: branch feat/mg-859-goldens-repin-labbin at 957e4c6b0 plus the switch
commit (old files still present while measuring). Old = the Python script or test of the R6-249/B5 suites run beside the
new C++ subcommand and CMake front end; every case is one tool call of the former test and the same call of the new
cmake -P driver, in the same order, on the same planted repository content.

Method: each call's exit code and its defect lines (output lines matching
`FAIL|REFUSED|ERROR|no cause|usage error|differs|lacks|added [|removed [|changed [|expected N responses|exactly one of|malformed|unlisted|not found|missing`)
after normalization (temporary roots to `<tmp>`, 64-hex hashes to `<h64>`, 7-40 hex commit shas to `<sha>`,
backslashes to '/'); digest = first 16 hex digits of the sha256 of the sorted unique normalized defect lines. The
old side ran under a logging wrapper of goldens_common.run / lab_bin_drop.main (scratch runner under out/, not
committed); git helper calls of the old tests are not cases. Machine record: tests/repo_check/parity/r6-284.json.

Result: 71 cases (67 planted + 4 current-tree), 0 differences. New-only cases (no old counterpart) are listed as n/a.

## Current tree

| check | old command | new command | old exit | new exit | defects old/new | equal |
|---|---|---|---|---|---|---|
| goldens (pins) | update_goldens.py --check-pins | mg_repo_check goldens check-pins | 0 | 0 | 0/0 (pins: OK 53 files 854 literals) | yes |
| model-ref-single-source | test_model_ref_single_source.py | mg_repo_check model-ref-single-source --with-planted | 0 | 0 | 0/0 | yes |
| repin-cause | repin_cause_check.py --range HEAD~40..HEAD | cmake -DRANGE=HEAD~40..HEAD -P cmake/repin_cause.cmake | 1 | 1 | 4/4 (same four 5a7be395f0a8 fixture events) | yes |
| lab-bin | lab_bin_drop.py --dry-run --allow-stale | cmake -DDRY_RUN=ON -DALLOW_STALE=ON -P cmake/lab_bin_drop.cmake | 0 | 0 | 0/0 (byte-identical plan text) | yes |

## Planted cases

### governance.r6_update_goldens_report (goldens)

| case | old exit | new exit | old defects | new defects | old digest | new digest | equal |
|---|---|---|---|---|---|---|---|
| reason-missing | 2 | 2 | 1 | 1 | dc5a2e47b692df30 | dc5a2e47b692df30 | yes |
| reason-empty-2 | 2 | 2 | 1 | 1 | dc5a2e47b692df30 | dc5a2e47b692df30 | yes |
| reason-empty-3 | 2 | 2 | 1 | 1 | dc5a2e47b692df30 | dc5a2e47b692df30 | yes |
| unknown-class | 2 | 2 | 1 | 1 | 832c96af8964f7bb | 832c96af8964f7bb | yes |
| dirty | 2 | 2 | 1 | 1 | e1a809f0e3eb239a | e1a809f0e3eb239a | yes |
| stale | 2 | 2 | 1 | 1 | 478aff56d62c210f | 478aff56d62c210f | yes |
| first-goldens | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| no-change | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| tool-added | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |

### governance.r6_pin_manifest (goldens)

| case | old exit | new exit | old defects | new defects | old digest | new digest | equal |
|---|---|---|---|---|---|---|---|
| real-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| real-library-copy | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| real-library-in-place | 1 | 1 | 1 | 1 | 14e846b08891872f | 14e846b08891872f | yes |
| planted-baseline | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| planted-in-place | 1 | 1 | 1 | 1 | 14e846b08891872f | 14e846b08891872f | yes |
| unlisted | 1 | 1 | 2 | 2 | 0c6d9da20fa743a8 | 0c6d9da20fa743a8 | yes |
| behaviour-no-property | 1 | 1 | 1 | 1 | 14e846b08891872f | 14e846b08891872f | yes |
| behaviour-unregistered | 1 | 1 | 1 | 1 | 14e846b08891872f | 14e846b08891872f | yes |
| input-count-drift | 1 | 1 | 1 | 1 | 14e846b08891872f | 14e846b08891872f | yes |
| behaviour-count-change | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| new-versions-unlisted | 1 | 1 | 2 | 2 | 5d6a2adb469dec55 | 5d6a2adb469dec55 | yes |
| pins-regenerate | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| new-versions-pass | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| pins-refuse-in-place | 1 | 1 | 1 | 1 | f8a3f9894814c81b | f8a3f9894814c81b | yes |

### governance.r6_mcp_interop_structural (goldens)

| case | old exit | new exit | old defects | new defects | old digest | new digest | equal |
|---|---|---|---|---|---|---|---|
| g1-session | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| g1-session2 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| g2-session | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| g2-session2 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| g3-session | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| g3-session2 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| match-session | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| match-session2 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| neg-added | 1 | 1 | 2 | 2 | 701167fe4d7672e6 | 701167fe4d7672e6 | yes |
| neg-removed | 1 | 1 | 2 | 2 | bbaf319f4d9c1ded | bbaf319f4d9c1ded | yes |
| neg-changed | 1 | 1 | 2 | 2 | 50476d627d00135a | 50476d627d00135a | yes |
| neg-nojsonrpc | 1 | 1 | 1 | 1 | 237aacb57688471e | 237aacb57688471e | yes |
| neg-both | 1 | 1 | 1 | 1 | 538f2befe361b5e7 | 538f2befe361b5e7 | yes |
| neg-extra | 1 | 1 | 1 | 1 | f9897123fb4e5523 | f9897123fb4e5523 | yes |
| model-ref-unlike | 1 | 1 | 1 | 1 | 73100e460eab8d47 | 73100e460eab8d47 | yes |
| schema-unlike | 1 | 1 | 1 | 1 | 73100e460eab8d47 | 73100e460eab8d47 | yes |
| g4-session | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| g4-session2 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| after-model-ref-edit | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| add-delta (new only) | - | 0 | - | - | - | - | n/a |
| edit-beta (new only) | - | 0 | - | - | - | - | n/a |
| model-ref-edit (new only) | - | 0 | - | - | - | - | n/a |

### governance.r6_repin_cause (repin-cause)

| case | old exit | new exit | old defects | new defects | old digest | new digest | equal |
|---|---|---|---|---|---|---|---|
| no-cause | 1 | 1 | 2 | 2 | 63782eb543df22ad | 63782eb543df22ad | yes |
| product | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| trailer-mg | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| trailer-sha | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| trailer-empty | 1 | 1 | 2 | 2 | f65c94bdb07a7da8 | f65c94bdb07a7da8 | yes |
| trailer-extra-words | 1 | 1 | 2 | 2 | f65c94bdb07a7da8 | f65c94bdb07a7da8 | yes |
| trailer-mid-line | 1 | 1 | 2 | 2 | 63782eb543df22ad | 63782eb543df22ad | yes |
| reason-entry | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| reason-prose | 1 | 1 | 2 | 2 | 63782eb543df22ad | 63782eb543df22ad | yes |
| added-file | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| deleted-file | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| merge-range | 0 | 0 | 1 | 1 | f8233ccd64b62b21 | f8233ccd64b62b21 | yes |
| hex-only-test-source | 1 | 1 | 2 | 2 | deee1d909f0c8ebd | deee1d909f0c8ebd | yes |
| bad-range | 2 | 2 | 1 | 1 | 5342c4e28d2e5664 | 5342c4e28d2e5664 | yes |
| no-range (new only) | - | 2 | - | - | - | - | n/a |

### governance.lab_bin_drop (lab-bin)

| case | old exit | new exit | old defects | new defects | old digest | new digest | equal |
|---|---|---|---|---|---|---|---|
| manifest | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| dirty-docs-lab | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| dirty-readme | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| prune-keep3 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| prune-keep0 | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| stale-refused | 2 | 2 | 1 | 1 | fc9d3dd2f7cdb752 | fc9d3dd2f7cdb752 | yes |
| stale-allowed | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| missing-refused | 2 | 2 | 1 | 1 | 6975e27a8a701060 | 6975e27a8a701060 | yes |
| dry-run | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| rerun-first | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| rerun-second | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| real-pe-capture (new only) | - | 0 | - | - | - | - | n/a |
| imports-not-pe (new only) | - | 1 | - | - | - | - | n/a |
| imports-real (new only) | - | 0 | - | - | - | - | n/a |
| self-test (new only) | - | 0 | - | - | - | - | n/a |

## Goldens byte identity (T023, `goldens update` vs update_goldens.py)

Two clean detached worktrees of 52b35b763 (the branch base; no src/ change since), file times set before the Release
build so the freshness refusal does not fire, then all four classes with the same reason "MG-859 parity run" and the
slot's Release build: old `python -I scripts/update_goldens.py --root . --build-dir <build> --reason ...` (exit 0,
"update_goldens: OK 0 changed"), new `cmake "-DREASON=..." -DROOT=. -DBUILD_DIR=<build> -P cmake/goldens_update.cmake`
(exit 0, "update_goldens: OK 0 changed"). sha256 of every golden (tests/fixtures/mcp/interop/*, round5 journey
oracles, pins-manifest.json, regression libraries; 20 files):

| tree | listing sha256 (sha256 of the "sha256 path" lines) |
|---|---|
| before (checkout) | 04048fd37e2d8c46f57dcae0dbacd2f2f9bd537dd58a64c92d3932c0409177fc |
| after old | 69987a365a42cdb61ee34552e340766151be984397c73c106e29a107daa090a8 |
| after new | 69987a365a42cdb61ee34552e340766151be984397c73c106e29a107daa090a8 |

After old and after new are identical file by file. Both differ from the checkout only in the five Round 5 journey
oracles, which the checkout holds with CRLF (core.autocrlf) and both tools write with LF (same text; "0 changed").

Per-file after (old = new):

```
b913318380acb8eda985ed3315387958b4eadbec927b0fa12afc41a1ef00d05d tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl
9731e2e83887c78475cfce76ff5112e1a6e1c688e0a5f1fda87436ed9f7b2063 tests/fixtures/mcp/interop/legacy_2025-11-25.in.jsonl
11f58715452e8653aed8764ec63ac91582c74b16b6541ca3191122b9da640357 tests/fixtures/mcp/interop/modern_2026-07-28.expected.jsonl
d3ceef04dae524d2bab299efa388923a5c9b3a423deaac9ed35dfe45c1b7ad1d tests/fixtures/mcp/interop/modern_2026-07-28.in.jsonl
e5e7ba91b556f0269f91ba9b27c472601a2d8f8ccd60403db1ecc5dd2b4b5918 tests/fixtures/mcp/interop/noise.expected.jsonl
acd37b0e0dc6640b630f0a42627505cda19801659be09492e7157089060b62ec tests/fixtures/mcp/interop/noise.in.jsonl
539193e38e82d71483b3004632f984fd48a1de2778873975998a8397eee3603c tests/fixtures/mcp/interop/resources_2026-07-28.expected.jsonl
ac67cc201ad22c0ae24238f092dc16334ee6940c661a2f5870a22a7746910b1e tests/fixtures/mcp/interop/resources_2026-07-28.in.jsonl
ac89f7913d22af89c5c6e283e65c64e22fdba4211fe1e355653deaff48b3bb28 tests/fixtures/mcp/interop/tools.catalog.txt
e9b62722d97d7398a12b82f296bd18027ea46f63de338cb6a7262f4f5f0c4dc9 tests/fixtures/pins-manifest.json
7bf8467b42261fadad50e132b0cdf7d37932b52792d748518cc1eb3b01972646 tests/fixtures/regression/library_v1.txt
7181aa889aca9555cf60ac402237cbdf57c9286614dda48f0497b8c0f8cdd51f tests/fixtures/regression/library_v2.txt
1d5739a6195dc38e80b64bf7e9790dba04e039f011faab72b5f996aa852b9026 tests/fixtures/regression/library_v3.txt
7c0c36e204ca13a426a8c3631943efe897eab8b32647e5d516485b09d410e0fd tests/fixtures/regression/library_v4.txt
2f4b05e721453996117539517ee7078f234579daf4576d4d82d6a0894f6458b5 tests/fixtures/round5_journeys/oracles/album_sequence_export.json
3811f77e26dc043d64d237d36f4435a84096489faf6b8e9f2b2d11ea11065210 tests/fixtures/round5_journeys/oracles/cli_album_process.json
6bfe1d109cce9c64cce7dce8b625b1b47fe943cb7bba7f2514b302710adeef1f tests/fixtures/round5_journeys/oracles/mcp_agent_song.json
f63d064885bf22bdcab465f0d89edba080a7a14e03de8d6783b11fbf23e75d13 tests/fixtures/round5_journeys/oracles/provider_failure_offline.json
3e7ba059ffcdfa94260334fd5ec867eec2c2a0f3727c37fef13e0df5f2aa3705 tests/fixtures/round5_journeys/oracles/song_claude_mock.json
0e34e5834e3d348412c284adf58a99229410ccc1ea93c20d831adba102cb26a5 tests/fixtures/round5_journeys/oracles/song_local_refused_repair.json
```

## Red runs (new drivers against main's mg_repo_check, which lacks the subcommands)

```
update_goldens exit=1 14 FAIL lines; last: 
pin_manifest exit=1 27 FAIL lines; last: 
mcp_structural exit=1 1 FAIL lines; last: 
repin_cause exit=1 20 FAIL lines; last: 
lab_bin exit=1 3 FAIL lines; last: 
model-ref exit=2
```

## Test names

`ctest --preset windows-msvc-release -N` sorted names before (ctest-names-before.txt) and after the switch
(ctest-names-after.txt): 1330 each, diff empty (ctest-names.diff, 0 bytes).

## Intended differences (not verdicts)

- LATEST.txt, manifest.json and env.ps1 are written with LF; the Python script wrote them in text mode (CRLF on
  Windows) and env.cmd as CR CR LF; env.cmd is now CRLF. Readers strip or parse JSON, so no consumer changes.
- Stage and .old folder names carry a random tag instead of the process id (standard C++ has no process id).
- Error texts of a program that cannot be started or times out keep their shape only (CMake's result text, "timeout
  after N s"; windeployqt timeout "windeployqt timed out after N seconds"), plan known issue U1.
