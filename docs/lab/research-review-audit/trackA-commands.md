# Track A: frozen command list and tolerance tables (research draft, 2026-12-09)

Scope: reproduction of the RC1 exploratory record of the frozen commit `3190b5597e03c27e7654af6060f7b9c455e4675c`.
The lead runs every command. Research checks every output. This file is a plan only. Nothing here was built or run
to write it, and no output under out/ was opened. It states no RC1 outcome.

Owner order, relayed by the PM on 2026-12-09: "ok first reporduce on windows, then on linux, then on macos".

| Order | Part | Host and build | Status |
|---|---|---|---|
| 1 | Step W: same-host recomputation | evidence PC, Windows, the frozen bin-root binaries (manifest cddd8b152) | row on main: item 40 / row 39 at eaaf3d76d |
| 2 | A-L1, A-L2, A-L3 | evidence PC, Linux under WSL2, `linux-gcc` build of 3190b5597, no patch | deviation item 38 / row 37 on main at 8d24fd057; starts only after W is complete and reviewed by research |
| 3 | M-L1, M-L2, M-L3 | owner's Mac, macOS arm64, `macos-appleclang` build of 3190b5597, no patch | row on main: item 39 / row 38 at cb74b0013; starts only after the Linux legs are reported |

Sources (read-only): `rev13-reproduction-plan.md` section 4 (file sha256 2d81d5ba... at the time of reading; lines
195-223 equal its HEAD blob of commit 44ec59b40), `docs/lab/paper/v2/reproduction-rules.md` (sha256 5aa2ef90...),
`scripts/experiments/frozen.json` at 3190b5597 (42 entries), `docs/lab/paper/experiments.md` sections 5-6,
`docs/lab/paper/v2/rp031-stage1-commands.md`, `docs/lab/paper/v2/rp031-report.md` section 5, and the command
registrations in `tools/evidence/*.cpp` and `src/cli/*.cpp` at 3190b5597. Every command name below was checked with
`git show 3190b5597:<path>`. Where none exists, the fallback is named.

## 0. Preamble: rules for every part

### 0.1 Placeholders

| Placeholder | Meaning |
|---|---|
| `{SRC}` | a fresh detached checkout of 3190b5597 on the host of the part (Windows: the frozen worktree `freeze-mg769`; Linux: a native ext4 path inside WSL2, not `/mnt/c`; Mac: a local APFS path) |
| `{WBIN}` | `out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/release` (frozen, Windows only) |
| `{WROOT}` | `out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c` (the bin-root) |
| `{LBIN}` | the folder of the `linux-gcc` Release outputs that holds `mg_evidence`, `mg_evidence_poll`, `midigenesis`, `midigenesis_ws`, `midigenesis_ws_mcp`, `midigenesis_studio_core` |
| `{MBIN}` | the same folder for the `macos-appleclang` Release build |
| `{BIN}` | `{WBIN}`, `{LBIN}` or `{MBIN}`, by part |
| `{EV}` | `{BIN}/mg_evidence` (`.exe` on Windows) |
| `{WS}` | `{BIN}/midigenesis_ws` (the studio CLI); `{MG}` = `{BIN}/midigenesis` |
| `{RV}` | the frozen `{WBIN}/mg_qt_tests.exe real_validation`, Windows only, used only for `spend-total` |
| `{DATA}` | the input copy: on Windows the custody folders; on Linux and the Mac a sparse checkout of the private MidiGenesis-out repository, named folders only |
| `{OUTREPO}`, `{OUTCOMMIT}` | the MidiGenesis-out clone the inputs come from, and its commit, logged once per part |
| `{REC}/E-NN` | the stored run-of-record folder of entry Exx in `{DATA}` (pattern `out/experiments/E-NN/<run-id>/`) |
| `{RESROOT}` | a checkout that holds the committed RC1 result files (`docs/lab/engineering/rounds/round6/results/E-NN/`) at `{RESCOMMIT}`; it is data only, the code is always the 3190b5597 build |
| `{X38}` | the regenerated X38 corpus that E13 and E56-E58 read, placed at the same root-relative path inside `{SRC}` |
| `{RP1}`, `{RP2}`, `{RPA}` | RP-031 stage 1 outputs (`O`), stage 2 outputs (`O2`), and the stored offline analysis folder of rp031-report.md section 5 |
| `{R1}`..`{R6}` | the stored output folders of supplement blocks R-1..R-6 (ranks 1-6 of rc1-supplement-spend-plan.md at 943095e2f) |
| `{REPRO}` | `repro/<part>/<utc>/`, a new empty folder per part and attempt, outside every repository and outside `{DATA}` |
| `{DEVIN_Exx}` | the dev-fixture input list that the entry's `research.r7_equiv_eNN` test uses at 3190b5597 (class D, else S, else P, as in section 2) |
| `{DEVSEEDS}` | a fixed seed list disjoint from `tests/fixtures/r6/manifest.json` `run_seeds` (`equiv run` refuses a registered seed); written into the part log before any run |

All output redirection uses a POSIX shell or `cmd /c`. On Windows never use a PowerShell `>` redirect: it re-encodes
the bytes and breaks every hash comparison below.

### 0.2 Build identity (log once per part, before any leg)

Windows (Step W):

```
I-W1  cmake -E sha256sum {WBIN}/*  > {REPRO}/binroot-sha256.txt
      (compare as a set with docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt at cddd8b152: 46 files, 0 extra, 0 missing)
I-W2  powershell -NoProfile -Command "(Get-Item C:/Windows/System32/ucrtbase.dll).VersionInfo.FileVersion" > {REPRO}/ucrtbase.txt
      (record value 10.0.26100.10248; another value means the reproduction-rules.md section 2a rule applies, and W reports it)
I-W3  {EV} freeze-env --root {SRC} --record {SRC}/docs/lab/engineering/rounds/round6/evidence-build.json --out {REPRO}/freeze-env.json
      (compare field by field with freeze-env.json of record commit 3b30d4a9b, sha256 0e65b221...)
I-W4  {EV} --version --json > {REPRO}/version-mg_evidence.json   (and the same for {WS}, {MG}, midigenesis_studio_core)
      (sourceCommit must be 3190b5597...; compiler MSVC 19.51.36260.0)
```

Note: `evidence-build.json` was committed in 3b30d4a9b, after 3190b5597. Read it from a checkout of 3b30d4a9b, or
copy that one file into `{REPRO}`, never into `{SRC}`.

Linux (A-L legs) and macOS (M-L legs):

```
I-L1  git -C {SRC} rev-parse HEAD                                   (must print 3190b5597e03c27e7654af6060f7b9c455e4675c)
I-L2  git -C {SRC} status --porcelain --ignored && git -C {SRC} diff --quiet   (empty: no patch of any kind)
I-L3  cmake --preset linux-gcc            then  cmake --build --preset linux-gcc-release        (Linux)
      cmake --preset macos-appleclang     then  cmake --build --preset macos-appleclang-release (Mac)
      (full logs kept; any change to a source, preset or CMake file = "not reproduced (platform patch needed)" for every leg of that part)
I-L4  toolchain.txt: { uname -a; cat /etc/os-release; gcc --version; g++ --version; ldd --version | head -1;
      cmake --version; ninja --version; qtpaths6 --qt-version; python3 -I --version; } > {REPRO}/toolchain.txt
      Mac: { uname -a; sw_vers; clang --version; xcrun --show-sdk-version; cmake --version; ninja --version;
      qtpaths6 --qt-version; python3 -I --version; } > {REPRO}/toolchain.txt
      Linux also: wsl.exe --version, run from Windows, appended
I-L5  (cd {BIN} && sha256sum mg_evidence mg_evidence_poll midigenesis midigenesis_ws midigenesis_ws_mcp midigenesis_studio_core) > {REPRO}/bin-manifest.txt
      (Mac: shasum -a 256 instead of sha256sum)
I-L6  {EV} --version --json > {REPRO}/version-mg_evidence.json      (and {WS}, {MG}, midigenesis_studio_core)
      (sourceCommit must be 3190b5597...; the compiler field names GCC or AppleClang)
```

The build is "same source", never "same binary". Binary sha256 values are logged and never compared with the record.

### 0.3 Network off

- **Linux.** Every leg command runs inside one network namespace with only loopback, a clean environment and no key:

  ```
  N-L1  unshare --net --map-root-user -- env -i HOME={HOME} PATH=/usr/local/bin:/usr/bin:/bin LANG=C.UTF-8 LC_ALL=C.UTF-8 TZ=UTC \
          QT_QPA_PLATFORM=offscreen PYTHONDONTWRITEBYTECODE=1 bash --noprofile --norc {REPRO}/leg.sh
  N-L2  (first lines of leg.sh)  ip -o link | tee {REPRO}/netns.txt     (only lo)
                                 env | grep -c -i -E 'key|token|anthropic|openai'   (must print 0)
  ```

- **Mac.** No namespace exists. Wi-Fi and Ethernet are off for the whole part (state logged with
  `networksetup -listallhardwareports` and `ifconfig -a` before and after), and every leg command runs under
  `sandbox-exec -p '(version 1)(allow default)(deny network-outbound (remote ip "*:*"))'` with the same `env -i` list
  as Linux. The same key check as N-L2 runs first.
- **Windows (W).** No command in W calls a provider, and no key may be in the environment
  (`cmd /c set | findstr /i "KEY TOKEN ANTHROPIC OPENAI"` prints nothing). The offline defaults of the frozen build
  hold. The lead may also disable the network adapter for the part; that choice is logged.

### 0.4 Spend total (each leg, before and after)

```
S-1  {RV} spend-total > {REPRO}/<leg>/spend-before.txt      (on the evidence PC, Windows, frozen binary)
S-2  cmake -E sha256sum {WIRELOGS}/* > {REPRO}/<leg>/wire-before.txt
     ... leg ...
S-3  {RV} spend-total > {REPRO}/<leg>/spend-after.txt
S-4  cmake -E sha256sum {WIRELOGS}/* > {REPRO}/<leg>/wire-after.txt
S-5  cmake -E compare_files spend-before.txt spend-after.txt  and  cmake -E compare_files wire-before.txt wire-after.txt   (both must be equal)
```

`spend-total` reads the key-ring ledger under `LOCALAPPDATA`, so it exists only on Windows. For the Linux and Mac legs
the lead runs S-1..S-5 on the evidence PC right before and right after each leg. `{WIRELOGS}` is the list of every
wire.jsonl of the RC1 paid folders. Any change voids the leg and is reported.

### 0.5 Input check (each leg, before and after)

For each named input folder `<f>` (the 40 entry run folders, `{X38}`, `{RP1}`, `{RP2}`, `{RPA}`, `{R1}`..`{R6}`):

```
H-1  git -C {OUTREPO} rev-parse HEAD > {REPRO}/outcommit.txt
H-2  git -C {OUTREPO} show {OUTCOMMIT}:<f>/MANIFEST.sha256 | cmp - {DATA}/<f>/MANIFEST.sha256      (the copy's manifest is the out-repo one)
H-3  (cd {DATA}/<f> && sha256sum -c --strict --quiet MANIFEST.sha256)    (Mac: shasum -a 256 -c; Windows: cmake -E sha256sum per file, compared as text)
H-4  (cd {DATA}/<f> && find . -type f ! -name MANIFEST.sha256 | sort) compared with the path column of MANIFEST.sha256   (no extra file)
H-5  for each songs/index.csv: cmake -E sha256sum per listed file, compared with its sha256 column (rp031-report.md step 2 rule)
```

- Transport to Linux and the Mac: `git clone --filter=blob:none --no-checkout {OUTREPO_URL}`, then
  `git sparse-checkout set --no-cone <f1> <f2> ...` with the named folders only, then `git checkout {OUTCOMMIT}`.
  The named list is written into the part log first. It names no holdout path. H-4 shows that nothing else arrived.
  No key travels with it.
- H-1..H-5 run again after the leg. Any difference is a custody failure, reported to the PM at once. The custody copy
  in MidiGenesis-out is the reference.

### 0.6 Excluded in every part

- E43 and E63: registered not_run, holdout sealed. Label: "not run in the record; nothing to reproduce". No command.
- The holdout in every form, and its backup. No command names, lists or searches them.
- The MIDI lane (deviation item 37) and the reserve-build outputs. Not inputs; not named.
- E46 timing values and every wall time; `audio.*` metrics (out of scope on Linux and the Mac; W compares no timing
  either, see section 1).

## 1. Step W: same-host recomputation (Windows, frozen binaries) — item 40 at eaaf3d76d

Label: "same host, same frozen binaries, recomputation". It is not a reproduction track and not an independent host.
Inputs: the same as A-L2 (section 3). Zero paid. Binaries: `{WBIN}`, checked by I-W1.

**Tolerance: exact everywhere.** Files byte-equal. JSON equal after canonical form, with only the excluded fields of
rev13 section 2 removed (wall time, dates, start_utc, end_utc, wall_ms, durations, host name, run ids, process ids,
absolute paths). Any other difference is a per-entry finding (nondeterminism or record error). It is never tolerated
and never given a tolerance class.

### 1.1 Per entry (40 entries: frozen.json less E43, E63)

```
W-1  cmake -E copy_directory {REC}/E-NN {REPRO}/W/E-NN/scratch
W-2  cmd /c "{EV} entry analyze --entry Exx --run {REPRO}/W/E-NN/scratch --mode registered --root {SRC} --json > {REPRO}/W/E-NN/analyze.json"
W-3  cmake -E sha256sum {REPRO}/W/E-NN/analyze.json
     (compare with envelope_sha256 of the analysis line in {REC}/E-NN/attempts.jsonl; if the recorded args differ from W-2 only
     by a path, compare the canonical `result` objects in W-4 instead and note it)
W-4  {EV} canon {REPRO}/W/E-NN/analyze.json --form pretty  and  {EV} canon {REC}/E-NN/result.json --form pretty
     (the analysis object of each, compared byte for byte)
W-5  {EV} equiv compare {REC}/E-NN {REPRO}/W/E-NN/scratch --class D --out {REPRO}/W/E-NN/compare.json --root {SRC}
     (every file verdict must be `identical`; `within_tolerance` is a finding in W)
W-6  {EV} result check --entry Exx --result {REC}/E-NN/result.json --root {SRC}
```

- `entry analyze` writes analysis files into its run folder, so it only ever gets the scratch copy.
- `--root` is required for E04, E32, E39, E50, E56 and E58 and harmless for the others.
- E26: W-2 re-derives the census from the stored bundles. Also run `W-7 {EV} bundle verify <bundle>` for every bundle
  that E26's steps.json names.

### 1.2 Round-level numbers

```
W-8   {EV} claims holm  --root {RESROOT} --out {REPRO}/W/release
W-9   {EV} claims table --root {RESROOT} --out {REPRO}/W/release
W-10  {EV} tables render --root {RESROOT} --out {REPRO}/W/release/tables --family-table {REPRO}/W/release/family-table.json
W-11  cmake -E compare_files <each file of {REPRO}/W/release> <the committed file of the same name under
      docs/lab/engineering/rounds/round6/evidence-release at {RESCOMMIT}>
W-12  {EV} results check --root {RESROOT}
```

### 1.3 Paid outputs, recompute only

The steps P-1..P-12 of section 6, with `{BIN}` = `{WBIN}`, under the exact rule above.

## 2. A-L1: dev fixtures, Linux vs frozen Windows binaries

No record data. Per entry, the first available dev-fixture class of the Round 7 equivalence report at 3190b5597 (its
table column "inputs"): class D for 22 entries (E01, E03, E04, E05, E07, E15, E17, E26, E29, E32, E44, E46, E47, E48,
E49, E51, E52, E56, E58, E59, E64, E65), class S for 17 (E02, E06, E08, E09, E10, E11, E13, E14, E31, E34, E35, E36,
E39, E41, E50, E57, E60), and class P for 1 (E42, which has no D or S input). Research rules before the leg whether
S and P count as "CI dev fixtures"; if not, those 18 entries have A-L1a only.

```
A1-0  ctest --preset linux-gcc-release --timeout 900 -R "^(evidence|research)\." --output-junit {REPRO}/A-L1/ctest.xml
      (A-L1a, platform check; compared as a pass set with the gate MG-963/20261209T200610Z test-release log on 3190b5597)
A1-1  {WBIN}/mg_evidence equiv run --entry Exx --old-rev 3190b5597 --inputs dev|synthetic|planted --bin {WBIN} \
        --out {REPRO}/A-L1/win/E-NN --seeds {DEVSEEDS} --input {DEVIN_Exx}... --root {SRC}   (the Windows {SRC})
A1-2  {LBIN}/mg_evidence equiv run --entry Exx --old-rev 3190b5597 --inputs dev|synthetic|planted --bin {LBIN} \
        --out {REPRO}/A-L1/linux/E-NN --seeds {DEVSEEDS} --input {DEVIN_Exx}... --root {SRC}
A1-3  {LBIN}/mg_evidence equiv compare <win current run folder> <linux current run folder> --class D|S|P \
        --causes {REPRO}/A-L1/causes.json --out {REPRO}/A-L1/E-NN-compare.json --root {SRC}
```

- A1-1 is the zero-cost Windows side step of rev13 section 4. `equiv run` gives its runners only `--dry-run` or
  `--mock` with `--dev-bin`, so registered mode cannot be reached.
- With `--old-rev 3190b5597`, both runner copies inside one `equiv run` are the same code. The cross-platform
  comparison is A1-3, between the two hosts' current-code run folders.
- A-L1 failures are reported before A-L2 starts. A-L2 still runs.

## 3. A-L2: recompute every reported number on Linux from the stored outputs

Inputs: the 40 RC1 offline entry run folders, the RP-031 stage 1 and 2 outputs, and supplement blocks R-1..R-6. No
provider call. The paid part (section 6) runs only after research's last evidence line is recorded.

```
A2-1  cp -a {REC}/E-NN {REPRO}/A-L2/E-NN/scratch
A2-2  {LBIN}/mg_evidence entry analyze --entry Exx --run {REPRO}/A-L2/E-NN/scratch --mode registered --root {SRC} --json > {REPRO}/A-L2/E-NN/analyze.json
A2-3  {LBIN}/mg_evidence canon {REPRO}/A-L2/E-NN/analyze.json --form pretty > analyze.canon.json  (and the same for {REC}/E-NN/result.json)
A2-4  {LBIN}/mg_evidence equiv compare {REC}/E-NN {REPRO}/A-L2/E-NN/scratch --class D --causes {REPRO}/A-L2/causes.json --out {REPRO}/A-L2/E-NN/compare.json --root {SRC}
A2-5  {LBIN}/mg_evidence bundle verify <bundle>          (E26 bundles only)
A2-6  {LBIN}/mg_evidence claims holm  --root {RESROOT} --out {REPRO}/A-L2/release
A2-7  {LBIN}/mg_evidence claims table --root {RESROOT} --out {REPRO}/A-L2/release
A2-8  {LBIN}/mg_evidence tables render --root {RESROOT} --out {REPRO}/A-L2/release/tables --family-table {REPRO}/A-L2/release/family-table.json
A2-9  cmake -E compare_files per rendered file, as W-11; a differing line goes to research with both values
A2-10 {LBIN}/mg_evidence results check --root {RESROOT}
      then P-1..P-12 of section 6 with {BIN} = {LBIN}
```

The analysis envelope sha256 (W-3) is not compared on Linux: float digits may differ within tolerance. The values are
compared in A2-4 and by research under the section 7 table.

## 4. A-L3: offline re-execution on Linux (RC1 offline entries only)

```
A3-1  {LBIN}/mg_evidence run --entry Exx --dev-bin {LBIN} --root {SRC} --out {REPRO}/A-L3/E-NN
      (no --seeds: the default seeds are the fixture manifest's run_seeds, as in the record; no --dry-run, no --mock)
A3-2  {LBIN}/mg_evidence equiv compare {REC}/E-NN {REPRO}/A-L3/E-NN --class D --causes {REPRO}/A-L3/causes.json --out {REPRO}/A-L3/E-NN/compare.json --root {SRC}
A3-3  per song: python3 -I -c "import sys; sys.path.insert(0, '{SRC}/scripts/experiments'); import smf; ..." over both .mid files,
      comparing smf.notes() lists and printing smf.first_difference() (note-level check, section 5 row "SMF files")
```

- Runs in matrix order. E06, E29, E41, E46 and E49 run last, in one quiet stretch with no other load, because E41 and
  E49 stop on `--max-seconds` and E46 counts would be read. E46 timing values are not compared.
- `--dev-bin` gives the runner's "dry" mode (manifest `of_record` false). Inputs and seeds are the registered ones;
  only the label differs. `of_record`, `mode` and `evidence_source_commit` are added to the excluded fields of A3-2
  with `--exclude`, and named in the report.
- **Commands that cannot be used on Linux at 3190b5597.** `mg_evidence reproduce --build-dir ... --track B`,
  `run-all --bin-root` and `run --bin-root` all check the build against evidence-build.json, whose compiler field is
  `MSVC 19.51.36260.0`. A GCC build therefore gets `wrong_build`. They are not used, and nothing is patched.
- **E26.** Its step list re-runs the pipeline and builds arm B in a clean room with the preset that evidence-build.json
  names (`windows-msvc`; `tools/evidence/cleanroom.cpp:153`). The A3-1 line is still run once as written. If the tool
  refuses the clean-room step, E26's A-L3 label is "not reproduced (clean-room step names the Windows preset)", and
  research rules on it. E26 keeps its A-L2 recompute.
- A3-3 has no `mg_evidence` or `studio` command: no command at 3190b5597 hashes notes from a stored .mid. The fallback
  uses the frozen `scripts/experiments/smf.py` (read, notes, first_difference) at that commit, with no new file.
  `notes_sha256` appears only where a studio output carries it; `reproduce_track.cpp` and `equiv compare` compare it
  there.

## 5. macOS: M-L1, M-L2, M-L3 — item 39 at cb74b0013

Proposed label: "A-ind (macOS arm64): independent host, cross-platform, same project team". Build: preset
`macos-appleclang`, build preset `macos-appleclang-release`, at 3190b5597, no patch (I-L1..I-L6). Network off and
spend check: section 0.3 and 0.4. Transport: section 0.5 (sparse checkout, named folders only, sha256 per file, 0
holdout paths, no keys).

| Mac leg | Same as | Commands |
|---|---|---|
| M-L1 | A-L1 | A1-0 with `ctest --preset macos-appleclang-release` (compared with the gate log and with A-L1a), A1-2 and A1-3 with `{MBIN}`; the Windows side A1-1 is reused from A-L1, not re-run |
| M-L2 | A-L2 | A2-1..A2-10 and P-1..P-12 with `{MBIN}` |
| M-L3 | A-L3 | A3-1..A3-3 with `{MBIN}` (`python3 -I` for A3-3), the same E26 and quiet-stretch notes |

Comparisons on the Mac use the **cross-architecture table** (section 7.2), not section 7.1. The record (Windows) stays
the reference. Mac results are never pooled with Linux or with the record. The tool's own classes
(`equiv compare`) are absolute; research re-classes every reported float difference under section 7.2 by hand.
`fp_contract` is not in the tool's cause list (`--causes` accepts only library_unspecified, toolchain_version,
input_drift, `equiv_classes.h`), so it is never written into a causes file. Research assigns it in the report, and
only once the owner's row adds it to the closed list.

## 6. Paid outputs: recompute only (W, A-L2, M-L2)

Order: after research's last evidence line. Inputs: `{RP1}`, `{RP2}`, `{RPA}`, `{R1}`..`{R6}`. Steps follow
rp031-report.md section 5. `{OUT}` = `{REPRO}/<leg>/paid`.

```
P-1   cost totals: no command at 3190b5597 sums a stored wire.jsonl offline (wireLogTotals is inside the paid tool).
      Fallback: a short python3 -I stdlib sum of charged_usd (decimal strings), input_tokens and output_tokens per wire.jsonl,
      written into the report as text, compared with result.json "wire_log_totals" and with the recorded totals (exact, decimal string).
P-2   provenance (C2): no command. Fallback: the same short python3 -I read, listing per wire line the model id, effort and timeout;
      the set must equal {claude-opus-5-5, medium, 600}.
P-3   {WS} studio mgl validate --mgl <plan.mgl> --json > {OUT}/<cell>/validate.json
P-4   {MG} mgl compile <plan.mgl> --out {OUT}/<cell>/s<seed>.mid --seed <seed>        (seeds 1-5)
P-5   cmake -E sha256sum {OUT}/<cell>/s<seed>.mid   compared with the stored realised song in {RPA}; then A3-3 note-level check
P-6   {WS} studio lab rank --pool <pool dir> --ranker composite --json > {OUT}/<brief>/rank.json        (arm D and rank 5 / D2)
P-7   {WS} studio lab arm --arm A0 --prompt <text> --seed 1 --out {OUT}/R/P0nn.mid --json              (arm R; prompt text read at run time, never committed)
P-8   {WS} studio lab attributes --brief {SRC}/scripts/experiments/prompt_attributes.json --prompt-id P0nn --score <song.mid> --mode e63 --json
P-9   {WS} studio stats paired --params '<registered params, the stored diffs file>' --json             (C vs A, B, D; ITT and per-protocol)
P-10  {WS} studio stats adjust --params '{"correction": "holm", "p": [...]}' --json
P-11  {WS} studio stats bootstrap --params '<stored params>' --json  and  {WS} studio stats describe --json
P-12  item 34 admission decisions (arm C room checks, stage 2 n): no command. Fallback: recomputed by hand from the logged costs
      with the rp031-stage1-commands.md formulas; must be identical.
```

- Every P output is compared with the stored file of the same step (`{EV} canon` then `cmake -E compare_files`
  for JSON, sha256 for .mid). The supplement blocks R-1..R-6 use the same steps for their arms.
- No paid line is re-run. No checkpoint is replayed. `real_validation` is used only for `spend-total`.

## 7. Tolerance tables

### 7.1 Frozen table (Linux legs), copied exactly from rev13-reproduction-plan.md section 4, lines 195-212

Equality criteria per output type (reproduction-rules.md §1, §2, §2a)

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

Column names: B1 / B3 = A-L1 / A-L3; B2 = A-L2 (rename of 2026-12-09, rev13 section 4 note). Failure rules, rev13
lines 214-223, apply as written: any needed patch makes every leg "not reproduced (platform patch needed)"; a value
outside its tolerance, or any difference in notes, counts, categories, signs or decisions, is a mismatch;
`float_order` within 10x tolerance passes with a note; `library_unspecified` is "not reproduced
(library_unspecified)" with the call named and shown on a scratch copy; anything else is `unexplained` and fails the
entry; A-L1 failures are reported before A-L2, and A-L2 still runs; Linux is never pooled with the record.

Tool gap: `equiv_classes.h` at 3190b5597 applies the absolute classes (1e-9, 1e-7, and 10x for statistic keys). It
has no 4 ULP or 1e-12 relative class. Research checks the "erfc, exp, log, lgamma" and "Derived statistics" rows by
hand from the reported differences and the `stats_calls` of each analysis envelope.

### 7.2 Cross-architecture table (Mac legs; item 39 at cb74b0013)

The 7.1 table, with these rows changed. Every other row, and every failure rule, is unchanged.

| Output | M-L1 / M-L3 | M-L2 |
|---|---|---|
| Ratios and shares in [0, 1] | relative 1e-9, absolute floor 1e-12 | relative 1e-9, absolute floor 1e-12 |
| Log- or exp-based values, fits | relative 1e-9, absolute floor 1e-12 | relative 1e-9, absolute floor 1e-12 |
| Correlations, Spearman rho | relative 1e-9, absolute floor 1e-12 | relative 1e-9, absolute floor 1e-12 |

- A value passes when |a - b| <= max(1e-9 x max(|a|, |b|), 1e-12).
- A difference explained by fused multiply-add contraction is labelled `fp_contract`. It passes within 10x the row's
  tolerance, with a note. It is shown like `float_order`: by recomputing the value from the stored inputs in higher
  precision, and by naming the expression.
- `library_unspecified`: as in 7.1.
- Discrete outputs stay exact: counts, labels, flags, ids, note hashes, outcome categories, signs, Holm rejections,
  interval-vs-margin verdicts, resampling draws, set-equal censuses.

### 7.3 Step W

Exact everywhere (section 1). No table.

## 8. Per-entry verdict vocabulary

| Label | When |
|---|---|
| reproduced | every compared value equal (tool verdict `identical` for every file) |
| reproduced within tolerance | Linux or Mac only: differences only of class `float_order` (or `fp_contract` on the Mac) within the table |
| failed (cause) | any mismatch with cause `unexplained`; or `input_drift` after its one allowed rerun |
| not reproduced (reason) | `library_unspecified` (call named), platform patch needed, clean-room step names the Windows preset (E26 A-L3 only, if refused), audio scope |
| not run in the record; nothing to reproduce | E43, E63 |
| out of scope | E46 timing values, every wall time, audio.* |
| W finding (nondeterminism) / W finding (record error) | Step W only: any difference at all. Never "within tolerance" |

Tool verdicts of `equiv compare` map as: `identical` -> reproduced; `within_tolerance` -> reproduced within tolerance
(Linux, Mac) or W finding (W); `not_reproduced` -> not reproduced (reason); `different` -> failed, with research
assigning one cause from the closed list. Paid outputs use the same labels per step P-1..P-12. One report per part:
`docs/lab/paper/v2/reproduction-W.md`, `reproduction-A.md`, `reproduction-M.md`.

## 9. What research checks

1. Before each part: the deviation row exists on main (W: item 40 / row 39 at eaaf3d76d; Linux: item 38 / row 37 at 8d24fd057; Mac:
   item 39 / row 38 at cb74b0013); this file's tables are unchanged since before the first output; the named-folder list has no holdout
   path; `{DEVSEEDS}` and the S/P ruling are written down.
2. Identity: I-W1..I-W4 or I-L1..I-L6 match. No patch (I-L2 empty). Toolchain logged. Binary sha256 logged, not
   compared.
3. Custody: H-1..H-5 equal before and after every leg. S-1..S-5 equal before and after every leg. Network log shows
   loopback only (Linux) or interfaces off and the sandbox profile (Mac).
4. Coverage: one row per entry for each of the 40 entries in every leg, plus E43 and E63 as not run; every P step for
   RP-031 and R-1..R-6.
5. Each difference: the first differing value, its table row, its class, exactly one cause, and for `float_order` or
   `fp_contract` the higher-precision recomputation. The hand checks of the 4 ULP and 1e-12 relative rows (tool gap,
   7.1). For Mac legs, the re-classing of every float difference under 7.2.
6. Fallback steps (A3-3, P-1, P-2, P-12): the exact text of each script or hand computation is in the report.
7. No step reruns to remove a mismatch, except one `input_drift` rerun on the correct inputs.
8. W must be complete and reviewed before A-L1 starts; A-L legs reported before M-L legs start.
