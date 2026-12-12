# Track A: frozen command list and tolerance tables (research DRAFT rev 2, 2026-12-09)

Status: **DRAFT. Not frozen.** Research freezes it after checking. Rev 2 answers every finding of
`trackA-commands-redteam.md` (2 blockers, 13 majors, 15 minors, gap rulings G1-G4). Section 11 maps each finding to
its fix.

Scope: reproduction of the RC1 exploratory record of the frozen commit `3190b5597e03c27e7654af6060f7b9c455e4675c`.
The lead runs every command. Research checks every output. This file is a plan only. Nothing here was built or run
to write it. No path under out/, the holdout, its backup or MidiGenesis-out was opened. It states no RC1 outcome.
The three pinned scripts were run only on synthetic files in a scratch folder, to check that they work.

Owner order, relayed by the PM on 2026-12-09: "ok first reporduce on windows, then on linux, then on macos".

| Order | Part | Host and build | Status |
|---|---|---|---|
| 1 | Step W: same-host recomputation | evidence PC, Windows, the frozen bin-root binaries (manifest cddd8b152) | row on main: item 40 / row 39 at eaaf3d76d |
| 2 | A-L1, A-L2, A-L3 | evidence PC, Linux under WSL2, `linux-gcc` build of 3190b5597, no patch | item 38 / row 37 on main at 8d24fd057; starts only after W is complete and reviewed by research |
| 3 | M-L1, M-L2, M-L3 | owner's Mac, macOS arm64, `macos-appleclang` build of 3190b5597, no patch | item 39 / row 38 at cb74b0013; starts only after the Linux legs are reported |

Sources (read-only):
- `rev13-reproduction-plan.md` at 44ec59b40 (sha256 2d81d5ba07ac...): equality table lines 235-252, failure rules
  lines 254-263.
- `docs/lab/paper/v2/reproduction-rules.md` at 01c45bfe0 (blob sha256 5291a33caf10...; rev 1 cited 5aa2ef90, which
  was wrong). Causes: lines 55-61.
- `docs/lab/paper/v2/rp031-stage1-commands.md` at ceccd8df3 and `rp031-report.md` section 5.
- `docs/lab/paper/experiments.md` sections 5-6.
- `scripts/experiments/frozen.json` at 3190b5597 (42 entries).
- Code at 3190b5597, read with `git show 3190b5597:<path>`: `tools/evidence/*.cpp`, `tools/evidence/entries/*.cpp`,
  `scripts/experiments/run_experiment.py`, `scripts/experiments/smf.py`, `tests/tools/real_validation.cpp`,
  `src/cli/version_cli.cpp`, `src/core/build_provenance.cpp`, `cmake/MidiGenesisCompilerFlags.cmake`.

Entry lists used below:
- **ALL40** (W, A-L2, M-L2, A-L1, M-L1): E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E13 E14 E15 E17 E26 E29 E31 E32
  E34 E35 E36 E39 E41 E42 E44 E46 E47 E48 E49 E50 E51 E52 E56 E57 E58 E59 E60 E64 E65.
- **RUN38** (A-L3, M-L3): ALL40 less E26 (ruling G2, section 4) and less E15 (rev 3, section 4). Rev 2 had RUN39 with E15.
- E43 and E63 are never in a loop. They are listed once per report as "not run in the record; nothing to reproduce".

## 0. Preamble: rules for every part

### 0.1 Placeholders

| Placeholder | Meaning |
|---|---|
| `{SRC}` | a fresh full clone of 3190b5597 made for this part, with `core.autocrlf=false` (section 0.4). Windows: a new folder, never the `freeze-mg769` worktree. Linux: a native ext4 path inside WSL2, not `/mnt/c`. Mac: a local APFS path |
| `{WBIN}` | `out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/release` (frozen, Windows only) |
| `{LBIN}`, `{MBIN}` | the folder of the `linux-gcc` or `macos-appleclang` Release outputs (`mg_evidence`, `mg_evidence_poll`, `midigenesis`, `midigenesis_ws`, `midigenesis_ws_mcp`, `midigenesis_studio_core`) |
| `{BIN}` | `{WBIN}`, `{LBIN}` or `{MBIN}`, by part |
| `{EV}` | `{BIN}/mg_evidence` (`.exe` on Windows), always an absolute path |
| `{WS}`, `{MG}` | `{BIN}/midigenesis_ws` (the studio CLI), `{BIN}/midigenesis` |
| `{RV}` | `{WBIN}/mg_qt_tests.exe real_validation`, Windows only, used only for `spend-total` |
| `{PY}` | Windows: `py -3 -I`. Linux and Mac: `python3 -I`. Never the bare `python3` alias on Windows |
| `{TS}` | `{REPRO}/ts`: the pinned scripts of section 0.2, taken from the commit that freezes this file |
| `{OUTREPO}`, `{OUTCOMMIT}` | Windows only: the MidiGenesis-out clone on the evidence PC and its commit, logged once per part |
| `{DATA}` | Windows: `{OUTREPO}` at `{OUTCOMMIT}`. Linux and Mac: the folder where the transport tar is unpacked (section 0.8) |
| `{REC}/E-NN` | the record's run output folder of entry Exx inside `{DATA}`: the folder that holds result.json, manifest.json, attempts.jsonl, steps.json, recorded/ and raw.json (if any). Located by section 0.9 |
| `{RECSONGS}/E-NN` | the record's songs folder of Exx inside `{DATA}`: the folder that manifest.json `songs.folder` names (it holds index.csv). Located by section 0.9 |
| `{RESROOT}` | a second fresh clone of 3190b5597 (`core.autocrlf=false`) plus only the record's `docs/lab/engineering/rounds/round6/results/` and `evidence-release/` folders, unpacked from `{DATA}` (section 1.2) |
| `{X38}` | not used. Deviation item 42 (74acb434b): the frozen build reads no route to the regenerated X38 corpus, so the 11 corpus entries ran without it. It is not a record input and is not in `{LIST}` (section 10.1, O7) |
| `{RP1}`, `{RP2}`, `{RPA}` | RP-031 stage 1 outputs (`O`), stage 2 outputs (`O2`), and the stored offline analysis folder of rp031-report.md section 5 |
| `{R1}`..`{R6}` | the stored output folders of supplement blocks R-1..R-6 (ranks 1-6 of rc1-supplement-spend-plan.md at 943095e2f) |
| `{REPRO}` | `repro/<part>/<utc>/`, a new empty folder per part and attempt, outside every repository and outside `{DATA}` |
| `{HOME}` | `{REPRO}/<leg>/home`, a new empty folder per leg (Linux and Mac) |

### 0.2 Pinned scripts

Three short standard-library Python files in `docs/lab/research-review-audit/trackA-scripts/`. They replace every
fallback of rev 1 (P-1, P-2, P-12, A3-3) and add the checks the red team asked for. Their text is committed with this
file. Each prints its usage when run with no argument.

| File | sha256 (committed LF bytes, draft rev 3) | Used for |
|---|---|---|
| `ta_json.py` | `7b3d92ee5f59f4cf40191c96cfc14d9854238a51f2d2128bfd5430f1251a8af1` | B2 extraction (`record`, `analyze`, `analyze --stop`), scratch root (`root`), B1 strip (`strip`), full diff (`diff`) |
| `ta_files.py` | `36fe8cfe5d1170a7b22e57d6b4dfa0b05becb9ef0bc2eb151648bc29a7b50324` | bin-root check, EOL check, transport tar (`pack`, `unpack`) and its repeat check (`index`), song check with smf, wire-log check, `call` |
| `ta_paid.py` | `c3d4a28430ce30abdd4d332f256a98c054d60ed868cd697b6121f134101e2422` | P-1 totals, P-2 provenance, share-file check, P-9a differences (`diffs`), P-12 room rule |

```
TS-1  git -c core.autocrlf=false -C <research checkout> archive <freeze commit of this file> docs/lab/research-review-audit/trackA-scripts > {REPRO}/ts.tar
      then unpack ts.tar into {TS} (tar -xf; on Windows the System32 tar.exe)
TS-2  cmake -E sha256sum {TS}/ta_json.py {TS}/ta_files.py {TS}/ta_paid.py > {REPRO}/ts-sha256.txt
      (each value must equal the table above, as re-listed at freeze; any other value stops the part)
TS-3  {PY} -c "import sys; print(sys.version); print(sys.executable)" > {REPRO}/python.txt
```

The scripts never open a network connection. Only `ta_files.py call` starts a program, and only the program named
after its `--`. On Linux and the Mac, ts.tar travels with the inputs (section 0.8, T-3) and TS-2 runs again there.

### 0.3 Shell rules

- Windows: every command runs from `cmd.exe`, not PowerShell and not Git Bash. PowerShell `>` re-encodes bytes. Git
  Bash rewrites `/`-paths for `cmd /c`.
- Every program path is absolute (cmd reads `/` in a relative program path as a switch).
- A program's stdout is never captured with a shell `>`. Use
  `{PY} {TS}/ta_files.py call --out <file> -- <program> <args>`. It runs the program with no shell, keeps stdout bytes
  as they are, and writes `<file>.err` and `<file>.run.json` (argv and exit code).
- JSON parameters (P-9..P-11) go in a file and are passed as one argument with `--params-file <file>` and `@PARAMS`.
- Prompt text (P-7) never goes on a command line, into shell history or into a log. `--prompt <tuning.json> <id>` and
  `@PROMPT` pass it as one argument; the log shows `<prompt P0nn>`.
- No `find`, glob or listing under out/ on any host. Every input folder is named in section 0.8.

### 0.4 Source identity (every part, before any build or leg)

Windows makes `{SRC}` from the local repository. Linux and the Mac make it from a bundle, so they need no credential
and no network.

```
I-S1  Windows:  git -C C:/GIT/MidiGenesis update-ref refs/repro/3190b5597 3190b5597e03c27e7654af6060f7b9c455e4675c
                git -C C:/GIT/MidiGenesis bundle create {REPRO}/src.bundle refs/repro/3190b5597
                git -C C:/GIT/MidiGenesis update-ref -d refs/repro/3190b5597
                (the bundle holds the full history of 3190b5597: the r7 oracle tests export older revisions)
I-S2  all:      git bundle verify {REPRO}/src.bundle
                git -c core.autocrlf=false clone --no-checkout {REPRO}/src.bundle {SRC}
                git -C {SRC} config core.autocrlf false
                git -C {SRC} checkout --detach 3190b5597e03c27e7654af6060f7b9c455e4675c
I-S3  git -C {SRC} rev-parse HEAD HEAD^{tree} > {REPRO}/src-identity.txt
      (must print 3190b5597e03c27e7654af6060f7b9c455e4675c and tree f6648b7dab9120eec5b78bcb8f6471346745ac63)
I-S4  git -C {SRC} status --porcelain --ignored   (empty)   and   git -C {SRC} diff --quiet   (exit 0)
I-S5  git -C {SRC} ls-files --eol > {REPRO}/eol.txt
      {PY} {TS}/ta_files.py eol {REPRO}/eol.txt   (0 lines: work tree bytes equal the committed bytes)
I-S6  Windows only, read-only: git -C <the root the record ran in> ls-files --eol > {REPRO}/record-root-eol.txt
      (the root is named from the record's run logs; this lets research explain a CRLF/LF hash difference; nothing is
      changed there)
```

The same `ls-files --eol` file from Windows, Linux and the Mac must be equal in its `w/` column for every file a leg
reads. Every byte comparison against a committed file uses `git show <commit>:<path>` bytes or the `git archive`
copy, never a Windows working-tree file.

### 0.5 Build identity

Windows (Step W):

```
I-W1  {PY} {TS}/ta_files.py binroot <bin-root-release-manifest.txt at cddd8b152, from git show> {WBIN}
      (every listed `sha256 size path` line, subfolders included; 46 files, 0 extra, 0 missing). Run again after W.
I-W2  ta_files.py call --out {REPRO}/ucrtbase.txt -- C:/Windows/System32/WindowsPowerShell/v1.0/powershell.exe -NoProfile
        -Command "(Get-Item C:/Windows/System32/ucrtbase.dll).VersionInfo.FileVersion"
      (record value 10.0.26100.10248. A different value is logged. W stays exact: every difference is still a W
      finding, never re-classed under reproduction-rules.md section 2a)
I-W3  git -C {SRC} show 3b30d4a9b:docs/lab/engineering/rounds/round6/evidence-build.json   (via ta_files.py call, into {REPRO}/evidence-build.json)
      {EV} freeze-env --root {SRC} --record {REPRO}/evidence-build.json --out {REPRO}/freeze-env.json
      (compare field by field with freeze-env.json of 3b30d4a9b, sha256 0e65b221d823...: python 3.12.10, ucrtbase,
      compiler MSVC 19.51.36260.0)
I-W4  ta_files.py call --out {REPRO}/version-<cli>.json -- {BIN}/<cli>.exe --version --json   for midigenesis,
      midigenesis_ws, midigenesis_ws_mcp
      (sourceCommit 3190b5597e03c27e7654af6060f7b9c455e4675c, compiler MSVC 19.51.36260.0, fpMode precise)
      and {EV} --version --json, logged only (it prints tool and version, no commit)
```

Linux (A-L legs) and macOS (M-L legs), after I-S1..I-S5:

```
I-L3  cmake --preset linux-gcc            then  cmake --build --preset linux-gcc-release        (Linux)
      cmake --preset macos-appleclang     then  cmake --build --preset macos-appleclang-release (Mac)
      (full logs kept; any change to a source, preset or CMake file = "not reproduced (platform patch needed)" for
      every leg of that part; I-S4 runs again after the build and may list only the build folder)
I-L4  toolchain.txt: { uname -a; cat /etc/os-release; gcc --version; g++ --version; ldd --version | head -1;
      cmake --version; ninja --version; qtpaths6 --qt-version; python3 -I --version; } > {REPRO}/toolchain.txt
      Mac: { uname -a; sw_vers; clang --version; xcrun --show-sdk-version; cmake --version; ninja --version;
      qtpaths6 --qt-version; python3 -I --version; } > {REPRO}/toolchain.txt
      Linux also: wsl.exe --version, run from Windows, appended
I-L5  (cd {BIN} && sha256sum mg_evidence mg_evidence_poll midigenesis midigenesis_ws midigenesis_ws_mcp midigenesis_studio_core) > {REPRO}/bin-manifest.txt
      (Mac: shasum -a 256. Logged after the build log ends; never compared with the record)
I-L6  {MG} --version --json, {WS} --version --json, {BIN}/midigenesis_ws_mcp --version --json, each via ta_files.py call
      (sourceCommit 3190b5597e03c27e7654af6060f7b9c455e4675c; compiler names GCC or AppleClang; fpMode "precise",
      which GCC and Clang report only when built with -ffp-contract=off, MG-983)
```

`mg_evidence --version --json` names no commit. The proof that `{LBIN}`/`{MBIN}` come from 3190b5597 is: the build
log from `{SRC}`, I-L6, and `evidence_source_commit` = 3190b5597... in every A3/M3 manifest (A3-3). The build is
"same source", never "same binary".

Python: the record's analysis steps ran in CPython 3.12.10 (freeze-env). The host version is logged (TS-3, I-L4). If
it differs, every difference of that part is reported with the label `toolchain_version`. That label never makes a
value pass: the value still needs its table row, else it is `unexplained`.

### 0.6 Network off, loopback on, clean HOME

- **Linux.** Every leg runs inside one new network namespace, with loopback up, a clean environment and an empty HOME:

  ```
  N-L1  unshare --net --map-root-user -- env -i HOME={HOME} PATH=/usr/local/bin:/usr/bin:/bin LANG=C.UTF-8 LC_ALL=C.UTF-8 TZ=UTC \
          QT_QPA_PLATFORM=offscreen PYTHONDONTWRITEBYTECODE=1 bash --noprofile --norc -e {REPRO}/<leg>/leg.sh
  N-L2  first lines of leg.sh:
          ip link set lo up
          ip -o link > {REPRO}/<leg>/netns-link.txt; ip -o addr > {REPRO}/<leg>/netns-addr.txt     (only lo, 127.0.0.1 and ::1)
          python3 -I -c "import socket; s=socket.socket(); s.bind(('127.0.0.1', 0)); s.listen(1); print('loopback ok')"
          n=$(env | grep -c -i -E 'key|token|anthropic|openai|dbus' || true); test "$n" = 0
          test -z "$(ls -A "$HOME")"
  ```

  The `|| true` keeps `grep -c` from stopping `bash -e` when it prints 0. With no D-Bus address and a new network
  namespace, the Secret Service credential store cannot be reached. `{HOME}` starts empty, so no studio settings or
  provider consent are read.
- **Mac.** No namespace exists. Wi-Fi and Ethernet are off for the whole part (state logged with
  `networksetup -listallhardwareports` and `ifconfig -a` before and after). Every leg command runs under
  `sandbox-exec -p '(version 1)(allow default)(deny network-outbound)(allow network-outbound (remote ip "localhost:*"))'`
  with the same `env -i` list and `{HOME}` as Linux. The same N-L2 key, HOME and loopback lines run first (no `ip`
  lines). Later rules win in the profile, so only localhost is allowed out.
- **Windows (W).** No command in W calls a provider. `cmd /c set | findstr /i "KEY TOKEN ANTHROPIC OPENAI"` prints
  nothing. This proves only that no key is in the environment. The key ring lives in the Windows credential store,
  and W never starts a command that reads it: the spend check (0.7) is the proof. The lead may also disable the
  network adapter; that choice is logged.

### 0.7 Spend proof

Each host proves zero spend in its own way.

- **Windows, each leg of every part** (also run by the lead right before and after each Linux or Mac leg, as a custody
  check of the Windows key ring; it cannot see a call made on Linux or the Mac):

  ```
  S-1  {RV} spend-total --out {REPRO}/<leg>/spend-before.json        (exit 0 required; exit 3 = ledger unreadable: the leg does not start)
  S-2  cmake -E copy "%LOCALAPPDATA%/MidiGenesis/MidiGenesis Studio/r6-share-research.jsonl" {REPRO}/<leg>/share-research-before.jsonl
       (and r6-share-engineering.jsonl the same way)
       ... leg ...
  S-3  {RV} spend-total --out {REPRO}/<leg>/spend-after.json          (exit 0 required)
  S-4  copy both share files again, as *-after.jsonl
  S-5  no paid stream active during the leg:  {PY} {TS}/ta_paid.py share share-research-before.jsonl share-research-after.jsonl
       (nothing appended) and the research share's spent_usd equal in S-1 and S-3.
       a paid stream active (RC1 research run or the MIDI lane, item 37):
       {PY} {TS}/ta_paid.py share share-research-before.jsonl share-research-after.jsonl <that stream's wire.jsonl>...
       (before is a byte prefix of after; every appended line's id is in the named stream's own wire log). The
       totals are then logged, not compared. The engineering share and the key-ring total are logged only while the
       MIDI lane runs.
  ```

- **Linux and Mac, each leg.** Spend is zero when all three hold:
  1. no key: the N-L2 key check prints 0; `{HOME}` was empty at the start; Mac only, before the part and outside the
     sandbox: `security find-generic-password -s MidiGenesis` reports that no item exists (it prints no secret);
  2. network off: N-L2 logs (Linux) or the interface logs and sandbox profile (Mac);
  3. no wire log written: `{PY} {TS}/ta_files.py nowire {REPRO}/<leg> {HOME} {SRC}/out` prints 0 after the leg.

### 0.8 Inputs: transport and custody

The named input list `{LIST}` is one relative folder per line: the 40 `{REC}/E-NN` and `{RECSONGS}/E-NN` folders, the
record's `results/` and `evidence-release/` folders, `{RP1}`, `{RP2}`, `{RPA}`, `{R1}`..`{R6}`, all
relative to `{DATA}`. Its line table is in section 10.1 (O7, closed in writing): known names are written there, and
the rest are filled from the run notes and the "Run path" and "MANIFEST sha256" columns of experiments.md section 5.
It is never built by searching out/. No line may contain "holdout".

On the evidence PC (Windows), by the lead, before each part:

```
H-1  git -C {OUTREPO} rev-parse HEAD > {REPRO}/outcommit.txt           (= {OUTCOMMIT})
H-2  per folder <f>: git -C {OUTREPO} show {OUTCOMMIT}:<f>/MANIFEST.sha256 (via ta_files.py call) compared with
     cmake -E compare_files to {DATA}/<f>/MANIFEST.sha256
H-3  per folder <f>: {PY} {TS}/ta_files.py manifest {DATA}/<f>      (every file's sha256; no missing and no extra file)
H-4  per songs folder: {PY} {TS}/ta_files.py songs {DATA}/<f> {DATA}/<f>   (each listed file equals its index.csv sha256)
T-1  {PY} {TS}/ta_files.py pack {DATA} {LIST} {REPRO}/inputs.tar
     (checks every folder name for "holdout" before opening any folder, then every file path; prints
     "holdout paths: 0" before it writes anything; refuses links; writes TRACKA-INDEX.sha256 inside the tar)
T-2  the tar's sha256 (printed by T-1) into the part log
```

Linux and Mac, before the first leg:

```
T-3  copy inputs.tar, ts.tar (TS-1) and src.bundle (I-S1) locally (Linux: cp from /mnt/c into ext4; Mac: a USB
     disk, or a local copy before the network is turned off); log the sha256 of each
T-4  unpack ts.tar into {TS} and run TS-2 (hashes as in section 0.2), then
     {PY} {TS}/ta_files.py unpack inputs.tar <T-2 sha256> {DATA}
     (checks the tar sha256, refuses any member that is not a regular file or has an unsafe name, then checks every
     file against TRACKA-INDEX.sha256)
T-5  H-3 and H-4 on every folder of {DATA}
```

No clone of MidiGenesis-out and no token on Linux or the Mac. H-3 and H-4 run again after every leg on every host. Any
difference is a custody failure, reported to the PM at once. The custody copy in MidiGenesis-out is the reference.

### 0.9 Record layout check (before the first leg of each part)

The run writes result.json, manifest.json, attempts.jsonl, steps.json, recorded/ and raw.json into its `--out` folder,
and songs into `<root>/out/experiments/E-NN/<stamp>/songs` (`tools/evidence/run.cpp:32`, `:333`, `:389-399`;
`entries/entry.cpp:419-421`). The custody layout is not cited anywhere yet. So, before the first leg, the lead writes
into the part log, for each of the 40 entries, from the MANIFEST.sha256 names only (no file opened):

- the folder that is `{REC}/E-NN` and the folder that is `{RECSONGS}/E-NN`;
- whether each of result.json, manifest.json, attempts.jsonl, steps.json, recorded/index.jsonl, raw.json and
  songs/index.csv is present.

Research checks the list before any output. The sha256 of each `{REC}/E-NN/result.json` must equal the "result.json
sha256" column of experiments.md section 5. A missing result.json, manifest.json, steps.json or attempts.jsonl stops
that entry before any leg; it is reported as a record finding.

### 0.10 Excluded in every part

- E43 and E63: registered not_run, holdout sealed. Label: "not run in the record; nothing to reproduce". No command.
- The holdout in every form, and its backup. No command names, lists or searches them.
  `scripts/experiments/holdout_attributes.json` and `tests/fixtures/r6/holdout/` exist in `{SRC}`; no command passes
  or opens them.
- The MIDI lane (deviation item 37) and the reserve-build outputs. Not inputs; not named.
- E46 timing values and every wall time; `audio.*` metrics (out of scope on Linux and the Mac; W compares no timing).

## 1. Step W: same-host recomputation (Windows, frozen binaries); item 40 at eaaf3d76d

Label: "same host, same frozen binaries, recomputation". It is not a reproduction track and not an independent host.
Inputs: `{DATA}` on the evidence PC. Zero paid. Binaries: `{WBIN}`, checked by I-W1 before and after.

**Tolerance: exact everywhere.** Files byte-equal. JSON equal after the section 1.1 extraction. Only the time and
host fields of `equiv compare`'s default exclusion list are dropped (started_utc, ended_utc, utc, timestamp,
duration_s, duration_ms, elapsed_s, elapsed_ms, host, hostname, pid, cwd, run_id, run_utc). Any other difference is a
per-entry W finding (nondeterminism or record error). It is never tolerated and never given a tolerance class.

### 1.1 Per entry (ALL40)

The record's result.json is the analysis result plus 13 keys the runner sets (`run.cpp` finishWith `addOrder`:
schema, entry, entry_sha256, mode, of_record, weight, family, moves, support_rule, exclusions, paper_consequence,
margin; and `fallback_used` from `run_render.cpp` finish()). The runner overwrites a key of that name in the analysis
result. The analysis result itself is `.result.result` of the `entry analyze --json` envelope
(`run_experiment.py:654-659`, `cli.cpp:59`, `entry.cpp:176-185`). Rule B2: candidate = that object less the 13 keys;
reference = the record result.json less the same 13 keys. Both are written in one canonical form by `ta_json.py`.

```
W-1  cmake -E copy_directory {REC}/E-NN {REPRO}/W/E-NN/scratch
W-1a set the scratch's root (section 1.1a)
W-2  take, in {REC}/E-NN/attempts.jsonl, the LAST line with kind "analysis" whose args start "entry", "analyze" and
     whose exit is 0. Run the same args with the run folder replaced by the scratch and the root by {SRC}:
     {PY} {TS}/ta_files.py call --out {REPRO}/W/E-NN/analyze.json -- {EV} entry analyze --entry Exx --run {REPRO}/W/E-NN/scratch
       --mode registered --root {SRC} [the recorded --stage/--code, if any] --json
W-3  cmake -E sha256sum {REPRO}/W/E-NN/analyze.json, compared with that line's envelope_sha256 (first check only; a
     difference that is only a path is noted, and W-4 decides)
W-4  {PY} {TS}/ta_json.py analyze {REPRO}/W/E-NN/analyze.json {REPRO}/W/E-NN/cand/result.json
     {PY} {TS}/ta_json.py record  {REC}/E-NN/result.json      {REPRO}/W/E-NN/ref/result.json
     cmake -E compare_files {REPRO}/W/E-NN/ref/result.json {REPRO}/W/E-NN/cand/result.json      (must be equal)
     {PY} {TS}/ta_json.py diff {REPRO}/W/E-NN/ref/result.json {REPRO}/W/E-NN/cand/result.json
       (leaves_compared > 0; lists every difference if W-4 is not equal)
W-5  raw.json: if the envelope's `.result.written` names raw.json, the record must hold raw.json too, and
     cmake -E compare_files {REC}/E-NN/raw.json {REPRO}/W/E-NN/scratch/raw.json must be equal.
     If only one side has raw.json, that is a W finding.
W-6  {EV} result check --entry Exx --result {REC}/E-NN/result.json --root {SRC}
W-7  dropped (rev 3): E26 was never run, so no bundle is named
```

- W-4 proves rule B2 on the record. If W-4 is not byte-equal for an entry, rule B2 is not proven for it: that entry
  is a W finding, and its A-L2 and M-L2 compare waits for research's ruling.
- `entry analyze` writes raw.json into its run folder, so it only ever gets the scratch copy.
- Which entries follow W-2 to W-5 unchanged, and what is done for the others, is fixed in the next section.

### 1.1a Extraction rule per entry (closes O1; the same in W, A-L2 and M-L2)

Read on 2026-12-12 in every `scripts/experiments/eNN/analysis.py` and in the runner (`tools/evidence/run.cpp:655-760`,
`run_render.cpp` finish()) at 3190b5597, and compared with the last analysis line of each recorded attempts.jsonl.

**What the runner does with an analysis result.** It sets the 13 keys of section 1.1 and changes nothing else, or it
replaces the whole result with `{"outcome": "not_run", "reason": ...}`. It replaces it in five cases: a refused check before the
run, an exception in the analysis, a technical failure, too few clusters for a checked method, and an invalid result. In a replaced
result the analysis output is not in the record, so W-4's comparison does not apply.

| Rule | Entries | What is compared |
|---|---|---|
| **Default** | E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E13 E14 E17 E29 E31 E34 E35 E36 E41 E42 E46 E47 E48 E49 E50 E51 E57 E59 E60 E64 E65 (32) | analysis.py returns the full `entry analyze` result unchanged. W-1 to W-5 as written. E04 and E50 also have earlier lines with `--stage` or `entry step`; only the last line counts. E13, E14, E29, E31, E35, E46, E51 and E57 are not_estimable in the record; they are compared in full like the others |
| **Staged root** | E39 | as default, but with `--root {STAGE39}` instead of `{SRC}` (below). The scratch's `frozen-beside.json` is also compared with the record's |
| **Stop object** | E56 E58 | analysis.py returned the `stop` object of `--stage plan`. Run that recorded line, then `ta_json.py analyze <analyze.json> <out> --stop`, and compare as in W-4. The reason text names 14 recorded sources absent from the checkout: `{SRC}` must not hold them either |
| **Same failure** | E32 | record: not_run, `analysis_error: RuntimeError`. The last line has exit 1. Run it and expect exit 1 and error code `evidence.internal.canon`. No value exists to compare. The later analysis E32-r3 used a corrected build and is not part of this reproduction |
| **Withheld result** | E52 | record: not_run, `method_not_validated: cluster_bootstrap_ci below 12 clusters`. Run the line and print only the cluster counts (command below): every count is 10, as in the record's `cluster_count` check. The withheld estimate in that file is never opened, printed, compared or reported |
| **Nothing to reproduce** | E15 E26 E44 | no command. E15: both attempts ended without a result.json (the bundle could not be written). E26: never run. E44: the analysis ended at the runner's 900 s limit twice, so the record holds no result; a recompute that finished would be a new output, not a reproduction |

E43 and E63 stay as in section 0.10.

**Run before W-2 and A2-2, for every entry: set the root in the scratch copy.** 14 recorded steps.json files hold the path of the
Windows worktree the record ran in (E05 E06 E10 E13 E14 E17 E34 E41 E42 E47 E48 E51 E60; E15 is not run), and the analysis of 11
of them reads repository files through that path, not through `--root`. On Linux and the Mac these would fail with a missing file. On
Windows they would read the old worktree, not `{SRC}`, and fail once it is removed. Only the scratch copy is changed:

```
W-1a  {PY} {TS}/ta_json.py root {REPRO}/W/E-NN/scratch/steps.json {SRC}     (prints the old and new value, or "unchanged")
```

The record's steps.json is never changed. No result.json holds an absolute path, so the change cannot appear in a compared value.
The envelope hash of W-3 covers the result and the list of files read, so W-3 can differ for this reason alone.

**`{STAGE39}`.** E39 reads the results of 16 other entries under `--root`. The run of record had them staged there
(`rc1/offline/E39-r3-staging.log`); a plain `{SRC}` would give "no recorded run" for all of them. `{STAGE39}` is a fresh clone of
3190b5597 (I-S2 to I-S4) plus, in `docs/lab/engineering/rounds/round6/results/E-NN/`, the record's result.json, manifest.json and,
where it exists, raw.json of E02 E03 E04 E05 E06 E08 E10 E17 E29 E31 E32 E47 E50 E52 E57 E59: 38 files, copied from `{REC}` and each
equal to the sha256 in the staging log. The family table must be absent, as in the record. `{RESROOT}` holds it, so it cannot be used here.

**E52, cluster counts only:**

```
{PY} -c "import json,sys; print(json.load(open(sys.argv[1],'rb'))['result']['cluster_bootstraps'])" {REPRO}/<leg>/E-52/analyze.json
```

**raw.json** is in the record for E02, E10, E17, E29, E47 and E50 only. For every other entry W-5 expects none on either side.

`{REPRO}` must never lie inside `{SRC}`: E50 records item paths relative to the root when they are under it.

### 1.2 Round-level numbers

```
W-8   {RESROOT}: second fresh clone of 3190b5597 (I-S2..I-S4), then unpack only the record's results/ and
      evidence-release/ folders from {DATA} into it
W-9   for p in docs/lab/round6/experiments-r6.md scripts/experiments/frozen.json docs/lab/round6/inventory.md
      docs/lab/engineering/rounds/round6/claim-table-rules.md scripts/experiments/evidence_registry.json:
      git -C {RESROOT} diff --quiet 3190b5597 -- <p>  and  git -C {RESROOT} status --porcelain -- <p>   (both empty)
      (the files `claims`, `tables` and `results` read under --root, `claims.cpp:77-82`, `:150-156`, `experiments.h:16-17`,
      `entries.h:15-16`: always the 3190b5597 bytes, never a later commit)
W-10  {EV} claims holm  --root {RESROOT} --out {REPRO}/W/release
W-11  {EV} claims table --root {RESROOT} --out {REPRO}/W/release
W-12  {EV} tables render --root {RESROOT} --out {REPRO}/W/release/tables --family-table {REPRO}/W/release/family-table.json
W-13  cmake -E compare_files <each file of {REPRO}/W/release> <the record file of the same name in {RESROOT}/docs/lab/engineering/rounds/round6/evidence-release>
      (the record copy comes from the tar, so its bytes are the committed or custody bytes, never a CRLF working tree)
W-14  {EV} results check --root {RESROOT}
W-15  I-W1 again (the bin-root is unchanged after W)
```

### 1.3 Paid outputs, recompute only

The steps P-1..P-12 of section 6, with `{BIN}` = `{WBIN}`, under the exact rule above.

## 2. A-L1: platform check on CI dev fixtures (Linux)

Ruling G1: A-L1 = A1-0 for all 40 entries. Classes S and P count as CI dev fixtures, because they are the CI test
inputs. `equiv run --input` never reaches the runner (`equiv_run.cpp:101-102`, `:185-188`, `:255-260`), so rev 1's
A1-1, A1-2 and A1-3 are dropped. No `{DEVIN}` or `{DEVSEEDS}` is needed.

```
A1-0a ctest --preset linux-gcc-release -N -R "^(evidence|research)\." > {REPRO}/A-L1/expected-tests.txt
      (written before the leg; research checks that it lists, for each of ALL40, that entry's `research.r7_equiv_eNN`
      harness or the entry's own named equivalence test, E42 with research.r7_equiv_e42 and its failing-verdict test)
A1-0b ctest --preset linux-gcc-release --timeout 900 -R "^(evidence|research)\." --output-junit {REPRO}/A-L1/ctest.xml
      (inside N-L1)
```

- Pass rule: every test in expected-tests.txt passes. A test in the gate MG-963/20261209T200610Z test-release log
  that is not registered on Linux is named with its reason (for example Windows-only); it is not a failure.
- A-L1 failures are reported before A-L2 starts. A-L2 still runs.

## 3. A-L2: recompute every reported number on Linux from the stored outputs

Inputs: `{DATA}` (ALL40, RP-031 stage 1 and 2, R-1..R-6). No provider call. The paid part (section 6) runs only after
research's last evidence line is recorded.

```
A2-1  cp -a {REC}/E-NN {REPRO}/A-L2/E-NN/scratch
A2-1a {PY} {TS}/ta_json.py root {REPRO}/A-L2/E-NN/scratch/steps.json {SRC}      (section 1.1a)
A2-2  {PY} {TS}/ta_files.py call --out {REPRO}/A-L2/E-NN/analyze.json -- {LBIN}/mg_evidence entry analyze --entry Exx
        --run {REPRO}/A-L2/E-NN/scratch --mode registered --root {SRC} [recorded --stage/--code] --json
      (the args are chosen as in W-2; E39 uses --root {STAGE39}; E15, E26 and E44 have no command; E32, E52, E56 and
      E58 follow section 1.1a)
A2-3  {PY} {TS}/ta_json.py analyze {REPRO}/A-L2/E-NN/analyze.json {REPRO}/A-L2/E-NN/cand/result.json
      {PY} {TS}/ta_json.py record  {REC}/E-NN/result.json         {REPRO}/A-L2/E-NN/ref/result.json
      (E56 and E58: `analyze ... --stop`. raw.json: copy the record's and the scratch's raw.json into ref/ and cand/ for
      the six entries of section 1.1a; raw.json on one side only is a failure)
A2-4  {LBIN}/mg_evidence equiv compare {REPRO}/A-L2/E-NN/ref {REPRO}/A-L2/E-NN/cand --class D
        --out {REPRO}/A-L2/E-NN/compare.json --root {SRC}
      (first pass only. `fields_compared` of result.json must be > 0; 0 is a failure, never "identical")
A2-5  {PY} {TS}/ta_json.py diff {REPRO}/A-L2/E-NN/ref/result.json {REPRO}/A-L2/E-NN/cand/result.json > {REPRO}/A-L2/E-NN/diff-result.tsv
      (and the same for raw.json; every difference is judged under section 7.1 by research)
A2-6  dropped (rev 3): E26 was never run, so no bundle is named
A2-7  {RESROOT} as W-8 and W-9 (second fresh clone from the bundle, then the record folders from {DATA})
A2-8  {LBIN}/mg_evidence claims holm  --root {RESROOT} --out {REPRO}/A-L2/release
A2-9  {LBIN}/mg_evidence claims table --root {RESROOT} --out {REPRO}/A-L2/release
A2-10 {LBIN}/mg_evidence tables render --root {RESROOT} --out {REPRO}/A-L2/release/tables --family-table {REPRO}/A-L2/release/family-table.json
A2-11 cmake -E compare_files per rendered file, as W-13; a JSON file that differs also gets ta_json.py diff; a
      differing text line goes to research with both values
A2-12 {LBIN}/mg_evidence results check --root {RESROOT}
      then P-1..P-12 of section 6 with {BIN} = {LBIN}
```

The envelope sha256 (W-3) is not compared on Linux: float digits may differ within tolerance. Values are judged in
A2-5 under section 7.1.

## 4. A-L3: offline re-execution on Linux (RUN38)

```
A3-1  {LBIN}/mg_evidence run --entry Exx --dev-bin {LBIN} --root {SRC} --out {REPRO}/A-L3/E-NN
      (no --seeds: the default seeds are the fixture manifest's run_seeds, as in the record; no --dry-run, no --mock)
A3-2  build two compare folders:
      {PY} {TS}/ta_json.py strip {REC}/E-NN/result.json      {REPRO}/A-L3/E-NN/cmp/ref/result.json --mode registered --of-record true
      {PY} {TS}/ta_json.py strip {REPRO}/A-L3/E-NN/result.json {REPRO}/A-L3/E-NN/cmp/new/result.json --mode dry --of-record false
      {PY} {TS}/ta_json.py strip {REC}/E-NN/manifest.json    .../cmp/ref/manifest.json --mode registered --of-record true --commit 3190b5597e03c27e7654af6060f7b9c455e4675c
      {PY} {TS}/ta_json.py strip {REPRO}/A-L3/E-NN/manifest.json .../cmp/new/manifest.json --mode dry --of-record false --commit 3190b5597e03c27e7654af6060f7b9c455e4675c
      cp raw.json of each side into cmp/ref and cmp/new when present (present on one side only = failure)
      cp -a {RECSONGS}/E-NN .../cmp/ref/songs
      cp -a <the folder that the new manifest.json `songs.folder` names, under {SRC}> .../cmp/new/songs
A3-3  {LBIN}/mg_evidence equiv compare {REPRO}/A-L3/E-NN/cmp/ref {REPRO}/A-L3/E-NN/cmp/new --class D
        --out {REPRO}/A-L3/E-NN/compare.json --root {SRC}
      (first pass only; no --exclude of any kind; `fields_compared` > 0 for result.json and manifest.json)
A3-4  {PY} {TS}/ta_json.py diff .../cmp/ref/result.json .../cmp/new/result.json --same <record run path> <new run path>
      (and raw.json; every value judged under section 7.1)
A3-5  {PY} {TS}/ta_files.py songs .../cmp/ref/songs .../cmp/new/songs --smf {SRC}/scripts/experiments/smf.py
```

- **B1.** `--exclude` is never passed. The tool drops an excluded name at every depth (`equiv_compare.cpp:108`), and
  `mode` is a real output field (key mode, E63 rule mode, E02, E49, brief targets). `strip` removes only the
  top-level `mode` and `of_record` and checks their values: `registered`/true for the record, `dry`/false for A3.
- **M7.** `evidence_source_commit` is kept in both manifests and asserted equal to 3190b5597.... In dry mode it is the
  binary's own `sourceCommit` (`run.cpp:500`). This is the in-band proof of the build.
- **M8.** The songs are compared where the run wrote them, copied into `songs/`. A file missing on either side is a
  failure, never a skip. `ta_files.py songs` also requires index.csv on both sides.
- **Song rule.** Per the 7.1 row "Song index": rows must be equal on file, kind, experiment, arm, unit, seed and model.
  The `command` column is reported only (it holds paths). A song with different bytes passes only if `smf.read`
  gives equal format and ppq, and `smf.notes()`, `smf.tempo_map()` and `smf.metre_map()` are equal; it is then a
  finding, not a failure. The smf.py file must have sha256 `11a4395b6999...` (3190b5597). Limit of this check:
  `notes()` pairs note-on and note-off first-in first-out per channel and pitch, and drops a note with no off.
  Control changes, program changes, pitch bend, sysex and other meta events are outside notes, tempo and metre; a
  difference in them alone is reported by `first_difference`, as a finding.
- **Order.** RUN38 in matrix order. E06, E29, E41, E46 and E49 run last, in one quiet stretch with no other load.
  E46 timing values are not compared.
- **E41 and E49 timeouts.** There is no `--max-seconds` at 3190b5597. Each analysis bounds a call with its own
  `TIMEOUT` and turns a slow call into an exclusion and `not_estimable` (`e41/analysis.py:20`, `:51`). An exclusion
  for a timeout that the record does not have is a count difference: a mismatch, cause `unexplained`, reported with
  the call named as "host timeout". It is never rerun.
- **E15 is not run in A-L3 or M-L3 (closes O4).** Two facts from the source at 3190b5597:
  1. *The expected endpoint set is empty, not "loopback only".* E15 counts every TCP or UDP endpoint owned by the measured
     CLI process, loopback included, plus canary text in undeclared output. The primary is that count, and one endpoint makes the
     outcome `contrary` (`entries/e15.cpp`, violations). Rev 2 was wrong to expect loopback endpoints. The loopback interface being up
     does not matter: an interface is not an endpoint of the process.
  2. *Linux and macOS cannot measure it.* `mg_evidence_poll run` reads the endpoint tables on Windows only. Elsewhere it runs
     the command unpolled and answers `not_supported` (`tools/evidence/poll/poll_main.cpp:211-224`). The runner does not copy that answer into
     steps.json (`run_steps.cpp:315-319`), so the analysis sees units with no endpoint list and no sample count and would count
     them as observed with 0 endpoints. A Linux run could therefore print `support` although nothing was observed. Such a result must
     never be produced or quoted.

  Label: "not reproduced (Windows-only measurement; the endpoint poller answers not_supported)". The record also holds no E15
  result to compare with (section 1.1a). The project's own tests treat E15 the same way: `tests/windows_only.cmake`
  disables `research.r6_e15_entry_1` to `_4` and `research.r7_equiv_e15` off Windows, so A1-0a lists them as disabled,
  with that reason. This is not an A-L1 failure.
- **Commands that cannot be used on Linux at 3190b5597.** `mg_evidence reproduce --build-dir ... --track B`,
  `run-all --bin-root` and `run --bin-root` check the build against evidence-build.json (compiler
  `MSVC 19.51.36260.0`), so a GCC build gets `wrong_build`. They are not used. Nothing is patched.
- **E26 (ruling G2).** A dry run runs no arm (`e26/analysis.py:10-11`, `entries/e26.cpp:346`), and arms A and
  A_repeat need `run-all --bin-root`. A3-1 is not run for E26. Label: "not reproduced (registered-only pipeline: a dry
  run runs no arm; arms need --bin-root)". E26 keeps its A-L2 recompute and `bundle verify`. No patch, and no
  `windows-msvc` configure on Linux or the Mac.

## 5. macOS: M-L1, M-L2, M-L3; item 39 at cb74b0013

Label: "A-ind (macOS arm64): independent host, cross-platform, same project team". Build: preset `macos-appleclang`,
build preset `macos-appleclang-release`, at 3190b5597, no patch (I-S1..I-S5, I-L3..I-L6). Network, HOME and spend:
sections 0.6 and 0.7. Inputs: section 0.8 (tar, no clone, no key).

| Mac leg | Same as | Commands |
|---|---|---|
| M-L1 | A-L1 | A1-0a and A1-0b with `ctest --preset macos-appleclang-release`, its own expected-tests.txt; compared with the gate log and with A-L1 as in section 2 |
| M-L2 | A-L2 | A2-1..A2-12 and P-1..P-12 with `{MBIN}` |
| M-L3 | A-L3 | A3-1..A3-5 for RUN38 with `{MBIN}` (`python3 -I`), the same E26, E15, E39, timeout and quiet-stretch rules |

Comparisons on the Mac use the **cross-architecture table** (section 7.2), not 7.1. The record (Windows) stays the
reference. Mac results are never pooled with Linux or with the record. The tool's `within_tolerance` is a first pass
only; research judges every non-identical value from the `ta_json.py diff` output under 7.2 (section 8).

## 6. Paid outputs: recompute only (W, A-L2, M-L2)

Order: after research's last evidence line. Inputs: `{RP1}`, `{RP2}`, `{RPA}`, `{R1}`..`{R6}`. Steps follow
rp031-report.md section 5. `{OUT}` = `{REPRO}/<leg>/paid`. Every program call below runs through
`{PY} {TS}/ta_files.py call --out <file> -- ...`; the `--out` file is the output named.

```
P-1   cost totals, per wire.jsonl:  {PY} {TS}/ta_paid.py totals <wire.jsonl> --against <that run's result.json>
      (the wireLogTotals() rule of real_validation.cpp:566-622: result lines only, charged_usd summed as a double in
      file order; integers exact, charged_usd the same double, printed with repr; wall_ms_sum not compared)
P-2   provenance (C2):  {PY} {TS}/ta_paid.py provenance <wire.jsonl> <that run's result.json>
      (dispatch models = {claude-opus-5-5}; summary model claude-opus-5-5; effort "medium". Timeout 600 is not stored
      in the wire log or the summary: it is checked from the recorded command line in the run notes, section 10.1 O5)
P-3   {WS} studio mgl validate --mgl <plan.mgl> --json                         -> {OUT}/<cell>/validate.json
P-4   {MG} mgl compile <plan.mgl> --out {OUT}/<cell>/s<seed>.mid --seed <seed>   (seeds 1-5)
P-5   {PY} {TS}/ta_files.py songs <stored songs folder> <a folder holding the P-4 songs and an index.csv built from them>
        --smf {SRC}/scripts/experiments/smf.py
      (or, per file, cmake -E sha256sum compared with the stored realised song in {RPA}; a byte difference gets the
      A3-5 note-level check)
P-6   {WS} studio lab rank --pool <pool dir> --ranker composite --json             -> {OUT}/<brief>/rank.json   (arm D and rank 5 / D2)
P-7   ta_files.py call --out {OUT}/R/P0nn.json --prompt {SRC}/docs/lab/engineering/protocol/prompts/tuning.json P0nn --
        {WS} studio lab arm --arm A0 --prompt @PROMPT --seed 1 --out {OUT}/R/P0nn.mid --json
      (tuning.json is in {SRC} at 3190b5597; the prompt text is never on a command line or in a log)
P-8   {WS} studio lab attributes --brief {SRC}/scripts/experiments/prompt_attributes.json --prompt-id P0nn --score <song.mid> --mode e63 --json
                                                  -> {OUT}/attributes/<arm>/P0nn/s<seed>.json  (arm A, B, C or D)
      (never scripts/experiments/holdout_attributes.json)
P-9a  per X in A, B, D:  {PY} {TS}/ta_paid.py diffs {OUT}/cells.csv {OUT}/attributes X {OUT}/diffs-C-X
      -> {OUT}/diffs-C-X-itt.json and {OUT}/diffs-C-X-pp.json, each compared with the stored file by ta_json.py diff
      (rule, file formats and a worked example: section 6.1)
P-9   --params-file <params with the rebuilt diffs> -- {WS} studio stats paired --params @PARAMS --json   (C vs A, B, D)
      and again with the stored diffs file; both outputs compared with the stored output
P-10  --params-file <holm params> -- {WS} studio stats adjust --params @PARAMS --json
P-11  --params-file <stored params> -- {WS} studio stats bootstrap --params @PARAMS --json   and   {WS} studio stats describe --json
P-12  item 34 admission decisions:
      arm C room rule: {PY} {TS}/ta_paid.py room <rooms.csv>
      (rows transcribed from the room log in run order; costs from P-1; rule quoted from rp031-stage1-commands.md at
      ceccd8df3 lines 72-74, 89-92 and 203-204; every logged decision must equal the rule)
      stage 2 n: recomputed by hand from the rule at lines 77-78 with the formula of section 10.1 O8, written into
      the part log before W
```

- Every P output is compared with the stored file of the same step: JSON by `ta_json.py diff` (exact on W; section 7
  on Linux and the Mac), .mid by sha256 then the note-level check. The supplement blocks R-1..R-6 use the same steps
  for their arms.
- No paid line is re-run. No checkpoint is replayed. `real_validation` is used only for `spend-total`.

### 6.1 The per-brief differences of P-9a (closes O6)

Rule, from rp031-report-v2.md section 5 (steps 5, 8, 9 and 12) and rulings §182:

1. `cells.csv` has the columns `brief,arm,status`, one row per brief P001 to P030 for each of the arms A, B, C and D. The status is
   the cell map's: `ok` (a plan exists; for arm D, the plan ranked first), `failed`, `uncertain` or `not_started`. It is written from the
   stored results, never from the attribute outputs.
2. The value of an `ok` cell is the mean of `.result.share` over engine seeds 1 to 5. `share` is already met / scored attributes.
3. A plan that realises at fewer than 5 of the 5 seeds is a failed cell. The script finds it by its missing files and prints it; each such
   cell is listed in the report.
4. ITT: a failed, uncertain or not started cell counts 0, so there are always 30 differences C - X. Per protocol: only briefs where both
   cells have a value.
5. Each output file is one JSON object, `{"diffs": [numbers in brief order]}`. `studio stats paired` at 3190b5597 refuses a `data` file
   that is a bare list, holds any key it does not know, or repeats a key given in the params (`src/cli/studio_stats_shared.h:25-43`).
6. Zero differences stay in the file. The test drops them by its default and returns their number as `zeros`, which is reported beside
   each p.

The means are kept as exact fractions until the last step. Added as decimals, two equal cells such as {1/3, 2/3, 1, 1/3, 0} and
{1, 0, 1/3, 1/3, 2/3} could differ in the last digit. The test would then count a non-zero difference or miss a tie. The stored
differences (XC-13) should be made with this same script; if they were made another way, a last-digit difference is judged by the
section 7 row, and a changed `zeros`, rank sum or p is a finding about the stored file.

Worked by hand on made-up numbers, then run (2026-12-12), with the same output:

| Brief | C shares, seeds 1-5 | C | A shares, seeds 1-5 | A | ITT C - A | Per protocol |
|---|---|---|---|---|---|---|
| P001 | 1, 1, 1, 1, 1 | 1 | 1/2, 1/2, 1/2, 1/2, 1 | 3/5 | 0.4 | 0.4 |
| P002 | 1/2 five times | 1/2 | 1/2 five times | 1/2 | 0.0 | 0.0 |
| P003 | 1, 1, 1 (two seeds missing) | failed | 1/2 five times | 1/2 | -0.5 | dropped |
| P004 | 1, 0, 1, 0, 1 | 3/5 | failed | - | 0.6 | dropped |
| P005 | failed | - | not started | - | 0.0 | dropped |
| P006 | 1/3, 2/3, 1, 1/3, 0 | 7/15 | 1, 0, 1/3, 1/3, 2/3 | 7/15 | 0.0 | 0.0 |

ITT: 6 differences, 3 of them zero. Per protocol: 3 differences, 2 of them zero.

The E57 sensitivity row (rulings §182 item 1) has no test and no differences file, so P-9a does not cover it; its P-8 outputs go into a
separate folder with `--mode e57` and are compared file by file.

## 7. Tolerance tables

### 7.1 Frozen table (Linux legs), copied exactly from rev13-reproduction-plan.md at 44ec59b40, lines 235-263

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

(End of the copy.) Names: B1 / B3 = A-L1 / A-L3, B2 = A-L2, and "Track B" in the copy = the Linux part (rename of
2026-12-09, rev13 section 4 note). Causes: reproduction-rules.md lines 55-61 at 01c45bfe0.

**How the table is applied (M1, M2, G3).**
- `equiv compare` is a first pass. Its classes are absolute and key-based (`equiv_classes.h:45-60`): statistic keys
  get 1e-8 or 1e-6, any pair in [0, 1] gets 1e-9, and `exp` also matches `expected` or `experiment`. It reports only
  the first difference per file (`equiv_compare.cpp:89`). So it never decides a pass.
- `ta_json.py diff` lists every differing leaf: path, both values, absolute and relative difference, ULP distance,
  the tool's class as a hint, and the pass flags of each rule. Research assigns each leaf to one table row and
  judges it there. A leaf research cannot assign is `unexplained`.
- 4 ULP row: a direct output of erfc, exp, log or lgamma passes at <= 4 ULP.
- Derived statistics row: passes at <= 1e-12 relative and within 10x its largest input tolerance. The inputs are
  named from the envelope's `stats_calls`. Where the input of the call cannot be named, the value is `unexplained`.
- `float_order` needs the higher-precision recomputation from the stored inputs (reproduction-rules.md line 55).

### 7.2 Cross-architecture table (Mac legs; item 39 at cb74b0013)

The 7.1 table, with these rows changed. Every other row, and every failure rule, is unchanged.

| Output | M-L1 / M-L3 | M-L2 |
|---|---|---|
| Ratios and shares in [0, 1] | relative 1e-9, absolute floor 1e-12 | relative 1e-9, absolute floor 1e-12 |
| Log- or exp-based values, fits | relative 1e-9, absolute floor 1e-12, capped at absolute 1e-7 | relative 1e-9, absolute floor 1e-12, capped at absolute 1e-7 |
| Correlations, Spearman rho | relative 1e-9, absolute floor 1e-12 | relative 1e-9, absolute floor 1e-12 |

- Ratios and correlations pass when |a - b| <= max(1e-9 x max(|a|, |b|), 1e-12). For values in [-1, 1] this is never
  looser than 7.1.
- Log/exp values pass when |a - b| <= min(1e-7, max(1e-9 x max(|a|, |b|), 1e-12)). The cap keeps the row never looser
  than 7.1 (without it, |x| = 5000 would allow 5e-6). `ta_json.py diff` prints both flags (`mac72`, `mac72_logexp`).
- No new cause. The first-party build has no contraction: every GCC and Clang target compiles with
  `-ffp-contract=off` (`cmake/MidiGenesisCompilerFlags.cmake:55-60`, MG-983), checked by `fpMode` "precise" in I-L6.
  A difference goes to `float_order` within the row, `library_unspecified` or `toolchain_version` from the closed list,
  else `unexplained`. A difference in CPython, libm or Qt falls under the 4 ULP row or `toolchain_version`. Any new
  cause needs an owner row appended before the first M output. A diagnostic build may show a mechanism but never sets
  a verdict.
- `library_unspecified`: as in 7.1.
- Discrete outputs stay exact: counts, labels, flags, ids, note hashes, outcome categories, signs, Holm rejections,
  interval-vs-margin verdicts, resampling draws, set-equal censuses.

### 7.3 Step W

Exact everywhere (section 1). No table. A changed ucrtbase does not change this.

## 8. Per-entry verdict vocabulary

| Label | When |
|---|---|
| reproduced | every compared value equal (`ta_json.py diff` with 0 differences and leaves_compared > 0; every file and song equal) |
| reproduced within tolerance | Linux or Mac only: every difference is a `float_order` difference that research placed in a table row and found within it (or within 10x, with a note) |
| failed (cause) | any mismatch with cause `unexplained`; or `input_drift` after its one allowed rerun |
| not reproduced (reason) | `library_unspecified` (call named), platform patch needed, registered-only pipeline (E26 A-L3/M-L3), Windows-only measurement (E15 A-L3/M-L3), audio scope |
| not run in the record; nothing to reproduce | E43, E63 |
| out of scope | E46 timing values, every wall time, audio.* |
| W finding (nondeterminism) / W finding (record error) | Step W only: any difference at all. Never "within tolerance" |

Tool verdicts of `equiv compare` are necessary, never sufficient:
- `identical` with `fields_compared` > 0 for each required file: research still checks that `ta_json.py diff` shows 0
  differences.
- `identical` with 0 fields compared, or a required file missing: failed.
- `within_tolerance`: research re-judges every value under the table (7.1 or 7.2) from the full diff. On W it is a W
  finding.
- `not_reproduced`: not reproduced (reason), with the reason checked by research.
- `different`: failed, with research assigning one cause from the closed list.

Paid outputs use the same labels per step P-1..P-12. One report per part: `docs/lab/paper/v2/reproduction-W.md`,
`reproduction-A.md`, `reproduction-M.md`.

## 9. What research checks

1. Before each part: the deviation row exists on main (W: item 40 / row 39 at eaaf3d76d; Linux: item 38 / row 37 at
   8d24fd057; Mac: item 39 / row 38 at cb74b0013). This file's tables and script hashes are unchanged since freeze.
   `{LIST}` has no holdout path. The 0.9 layout list is checked. Every open item of section 10 is closed.
2. Identity: TS-1..TS-3, I-S1..I-S6, I-W1..I-W4 or I-L3..I-L6 as listed. No patch. Toolchain and Python logged.
   Binary sha256 logged, not compared.
3. Custody: H-1..H-4 and T-1..T-5 equal before and after every leg. Spend proof of 0.7 for every leg. Network and
   loopback logs (Linux), interface logs and sandbox profile (Mac).
4. Coverage: one row per entry for ALL40 in W, A-L1, A-L2, M-L1, M-L2; RUN38 plus the E15 and E26 labels in A-L3 and M-L3; E43
   and E63 as not run; every P step for RP-031 and R-1..R-6.
5. Each difference: from the full diff, its table row, its class, exactly one cause; for `float_order` the
   higher-precision recomputation; for the 4 ULP and derived-statistics rows the `stats_calls` input.
6. Every fallback is one of the pinned scripts with its listed sha256. No other script is used.
7. No step reruns to remove a mismatch, except one `input_drift` rerun on the correct inputs.
8. W must be complete and reviewed before A-L1 starts. A-L legs are reported before M-L legs start.

## 10. Open items before freeze

"To confirm on a dev fixture before freeze" means: run the named step once on development inputs (never record
data, never the holdout), show the result to research, and record the outcome here before freeze.

| Id | Item | How it closes |
|---|---|---|
| O1 | B2 rule per entry: field names are confirmed from the source (section 1.1). Rev 2 left open whether each analysis.py returns the `entry analyze` result unchanged, and which entries end early | **closed by reading the source (2026-12-12)**, as rulings §185 allows: section 1.1a gives the rule per entry. No program was run, so the dev-fixture run of rev 2 is replaced, not done |
| O2 | N-L1 runs as uid 0 inside the namespace (`--map-root-user`); a test that checks an unwritable folder may fail only for that reason | to confirm on a dev fixture before freeze: A1-0b once under N-L1. If a test fails only for uid 0, use `unshare --net --map-root-user -- sh -c 'ip link set lo up && exec unshare --user --map-user=<outer uid> --map-group=<outer gid> -- env -i ...'` (util-linux 2.39 or later) and log the form used |
| O3 | Mac sandbox profile with localhost allowed | to confirm on a dev fixture before freeze: M-L1 once under the profile; the loopback probe passes |
| O4 | E15 expected endpoint set under N-L1 and the Mac profile | **closed by reading the source (2026-12-12)**: the set is empty, and it can only be measured on Windows, so E15 is not run in A-L3 or M-L3 (section 4) |
| O5 | P-2 timeout: no stored field at 3190b5597 | **closed in writing (2026-12-09)**: record line and check in section 10.1. The run-notes file name and sha256 are filled from the run notes |
| O6 | P-9a rebuild of the diffs from P-8 outputs | **closed (2026-12-12)**: `ta_paid.py diffs`, section 6.1. Tested on made-up numbers only. The stored files do not exist yet; XC-13 must write them in the form of section 6.1 point 5 |
| O7 | `{LIST}`: the named input folders and the record layout | **closed in writing (2026-12-09)**: line table and record layout in section 10.1. Values unknown before the runs are marked "filled from the run notes"; research checks the lead's list against the table before T-1 |
| O8 | P-12 stage 2 n: the wording at rp031-stage1-commands.md lines 77-78 does not say whether the per-brief cost sums 2x each arm's maximum | **closed in writing (2026-12-09)**: formula and adopted reading in section 10.1. A pinned subcommand is not added; the scripts are unchanged |

### 10.1 Closures of O5, O7 and O8 (writing only)

Sources, read only: `docs/lab/paper/v2/rp031-stage1-commands.md` (lines cited below), `rp031-protocol.md` §4,
`paid-supplement-draft.md` §3-§4, `docs/lab/paper/deviations.md` items 32, 33 and 42,
`docs/lab/paper/experiments.md` sections 5 and 6, `rc1-supplement-block-checks.md` sections 2 and 4,
`rc1-disclosure-register.md` (the three 2026-12-09 addenda), `operator-contract.md:173-174`, and
`tests/tools/real_validation.cpp` at 3190b5597 by `git show`. Nothing under out/ or MidiGenesis-out was opened.

**O5. The record line P-2 checks for `--timeout 600`.**

- Record: the operator log in the run notes (MidiGenesis-out). It holds one line per paid invocation with the exact
  command line as run (operator-contract.md:173-174; rp031-stage1-commands.md:59; rc1-supplement-block-checks.md
  section 4, "Every line as run"). File name, path and sha256: filled from the run notes, and logged in the part log
  before W.
- Lines in scope: every `bench` and `aisong` line without `--dry-run` in RP-031 stage 1, stage 2 (C2 and the variance
  block included) and R-1..R-6. Not in scope: the step 0 dry runs, the refused `connect` line (no timeout flag) and
  the arm C P001 rc 2 attempt (nothing sent).
- Expected form of the command-line field (after the runner name, rv.sh or rv2.sh, whose arguments are byte-identical):
  `RV bench|aisong --provider claude --model claude-opus-5-5 --share research --cap <cap> ... --timeout 600 ... --out <folder>`
  (rp031-stage1-commands.md:23-24, :44-46, :179-198; rc1-supplement-block-checks.md:42-44).
- Check, per line: split on spaces; the token `--timeout` occurs exactly once; the next token is exactly `600`. The
  line's `--out` value names the folder of the result.json that P-2 reads, so lines and results match one to one.
  The count of lines equals the count of paid result.json files (filled from the run notes).
- A missing line, a missing flag or another value is a P-2 mismatch, cause `unexplained` (the closed list has no other
  fit), reported with "timeout not recorded" and never rerun. A
  missing flag matters: at 3190b5597 `bench` and `aisong` default to 300 s for Claude
  (real_validation.cpp:2319, :2887), and neither result.json nor the wire log stores the value.
- The check is done by hand and its outcome is written into the part log. `ta_paid.py` is not changed.

**O7. `{LIST}` and the record layout.**

The `{LIST}` file holds only the first column below, one folder per line, relative to `{DATA}`, with no comment lines
(`ta_files.py pack` reads every non-empty line as a folder). The lead writes it from the run notes. Research checks it
against this table before T-1. "Run notes" means the run notes and operator log in MidiGenesis-out.

| Line (relative to `{DATA}`) | Placeholder | Source of the name | Record files expected (0.9) |
|---|---|---|---|
| `rp031/<stage 1 run id>` | `{RP1}` | rp031-stage1-commands.md:17 gives `rp031/<run-id>/`; the run id is filled from the run notes | subfolders `00-preflight`, `00-dry-ab`, `00-dry-d`, `00-dry-c`, `02-ab`, `03-d`, `04-c-P001`..`04-c-P006` with each `-work` folder, `songs` (:31-46, :125); `01-connect` only if the refused line wrote one. Per paid folder: result.json, the wire log (name filled from the run notes), checkpoint.jsonl |
| `rp031/stage2` | `{RP2}` | rp031-stage1-commands.md:159 | root files `ab-checkpoint.jsonl`, `d-checkpoint.jsonl`, `var-checkpoint.jsonl`; folders `b2-ab`..`b5-ab`, `b2-d`..`b5-d`, `c-P007`..`c-P030`, `c2-P001`..`c2-P030` (each with its `-work` folder), `var-a`, `songs` (:166-198). `c-P011` is a failed brief (rc 3, :214-219) and stays in |
| `<RP-031 analysis folder>` | `{RPA}` | filled from the run notes (rp031-report.md section 5 names no folder) | the step 6-13 outputs: pool and rank files, arm R songs, validate and compile outputs, attributes outputs, diffs, stats outputs |
| `rc1-supp/R1-B2B4` | `{R1}` | rc1-supplement-block-checks.md:40, :49 | result.json, wire log, checkpoint.jsonl |
| `rc1-supp/R2-A-low`, `rc1-supp/R2-A-high-n6`, `rc1-supp/R2-A-high` | `{R2}` | :57-60 (research's proposed names; the lead's logged names govern, :52-54) | as R-1 |
| `rc1-supp/R3-C3-P001`..`P030`, each with `-work` | `{R3}` | :61 | per brief: result.json, wire log, checkpoint.jsonl |
| `rc1-supp/R4-Clow-P0nn`, `rc1-supp/R4-Chigh-P0nn`, each with `-work` | `{R4}` | :62, with `<e>` as logged | as R-3 |
| `rc1-supp/R5-D2`, `rc1-supp/R5-D2-rank` | `{R5}` | :63-64 | as R-1, plus the rank output |
| `rc1-supp/R6-C4-P001`..`P015`, each with `-work` | `{R6}` | :65 | as R-3 |
| `rc1-supp/songs` | (keep-copy of R-1..R-6) | :43, :205-207 | index.csv and the listed songs. If a MIDI-lane line wrote into it, stop and report (0.10) |
| `<record results folder>` | `results/` of `{RESROOT}` | filled from the run notes | the record's `docs/lab/engineering/rounds/round6/results/` |
| `<record evidence-release folder>` | `evidence-release/` of `{RESROOT}` | filled from the run notes | as stored |
| `<offline root>/E-NN/<run id>`, 40 lines (ALL40) | `{REC}/E-NN` | experiments.md section 5 "Run path" column once filled, else the run notes; the run root pattern is `out/experiments/E-NN/<run-id>/` (experiments.md:455) | result.json, manifest.json, attempts.jsonl, steps.json, recorded/index.jsonl, raw.json if any, MANIFEST.sha256 |
| `<offline songs root>/E-NN/<stamp>/songs`, one line per entry whose manifest names a songs folder | `{RECSONGS}/E-NN` | manifest.json `songs.folder` names, via the run notes; never opened to find it | index.csv and the listed songs |

- Partly or not run blocks: only the R ranks included in the fit log (F3) get lines; a cut block lists the folders it
  wrote. A rank not run gets no line.
- Offline attempts. The `{REC}` line names the attempt that ran: `E15-r3` for E15, and `Exx-r2` for E03, E04, E08,
  E17, E31, E32 and E52 (rc1-disclosure-register.md, addenda "offline execution root" and "offline root at the
  freeze-record commit"), unless the run notes show a later attempt. The refused folders (`Exx/`, `E15-r2/`) hold no
  result values. They are not inputs and are not in `{LIST}`. They appear in the 0.9 layout list as "refused, kept".
- Not in `{LIST}`: E43 and E63; the holdout and its backup; `{X38}` (deviation item 42); the MIDI lane and the
  reserve-build outputs (0.10).
- Fixed checks on the written list: no line contains "holdout"; no line is absolute or holds `..`; the 40 `{REC}`
  lines are exactly ALL40; each `{REC}` result.json sha256 equals the experiments.md section 5 column (0.9).

**O8. The stage 2 n formula.**

Rule (rp031-stage1-commands.md:77-78): "n is the largest in the fixed brief order whose cost, at 2x the measured
per-cell maximum of every arm (with C's second sample), fits the remaining balance less 1.00 USD (row 33), capped at
30." Background: rp031-protocol.md §4 (largest n in the fixed brief order that fits), paid-supplement-draft.md §3 (each
block priced at 2x) and §4 item 2, deviation item 33 (1.00 margin, can only lower n).

Symbols, all read from the record:
- `mA`, `mB`, `mC`, `mD`: the largest charged USD of one stage 1 cell of that arm, from that arm's wire log (P-1),
  results mapped to cells in order by each cell's request count (:139-140). An arm D cell is one brief's k = 10 plans.
  An arm C cell is one aisong brief, failed briefs included.
- `mC2 = mC` (C's second sample is priced at C's stage 1 maximum; stage 1 has no C2 cell). The variance block is 3
  extra arm A samples per brief, priced `3 x mA`.
- `S`, `R`: research share spent and reserved from `RV spend-total`, read after stage 1 and before the first stage 2
  call (run notes).

Formula:

```
cost(n) = (n - 6) x 2 x (mA + mB + mC + mD)  +  n x 2 x (mC2 + 3 x mA)
n       = the largest n in 6..30 with cost(n) <= (500.00 - S - R) - 1.00
```

The first term covers the new briefs P007..Pn in arms A, B, C and D (P001-P006 are paid in stage 1 and replayed at 0
USD). The second term covers C2 and the variance block, which run on all n briefs. n counts briefs from P001 in the
fixed order. Stage 2 never goes below the 6 briefs of stage 1.

Adopted reading: the per-brief cost is the sum, over arms, of 2x each arm's own measured maximum. Reasons:
1. The text says "2x the measured per-cell maximum of every arm". That is a maximum per arm, not one maximum over
   all arms.
2. It matches the registered budget: paid-supplement-draft.md §3 prices each block separately and doubles each.
3. It is the computation research recorded before any stage 2 call (:139-156; A 0.164776, B 0.119724, D 0.820440, C
   0.769500; remaining 431.312618, less 1.00 = 430.312618; cost(30) = 89.973120 + 75.829680 = 165.802800; n = 30).

The other reading, 2x the single largest cell maximum over all arms (0.820440) for every arm and sample, gives
cost(30) = 24 x 4 x 1.640880 + 30 x 4 x 1.640880 = 354.430080. That is also at most 430.312618, so n = 30 under both
readings. The choice does not change n in this record.

P-12 check: recompute `mA..mD` from P-1, read `S` and `R` from the run notes, evaluate cost(n) for n = 6..30, and
confirm that n = 30 and that the logged figures at :142-155 equal the recomputed ones. Any difference is reported
with the recomputed value. Nothing is rerun.

## 11. Disposition of the red-team findings

| Id | Finding | Fix | Where |
|---|---|---|---|
| B1 | `--exclude mode` hides key-mode and verdict differences at every depth | never pass `--exclude`; `ta_json.py strip` drops only top-level `$.mode` and `$.of_record` and checks their values | 0.2, 4 (A3-2, A3-3, B1 note) |
| B2 | W and A-L2 compared the record with its own copy | frozen extraction rule (`.result.result` against result.json less 13 runner keys), byte-equal on W, then tool first pass with `fields_compared` > 0 and full diff on Linux and the Mac | 1.1 (W-2..W-5), 3 (A2-2..A2-5), O1 |
| M1 | tool `within_tolerance` looser than the table | tool is a first pass; every value re-judged under the table from the full diff | 7.1 "How the table is applied", 8 |
| M2 | tool shows only the first difference | `ta_json.py diff` lists every leaf, for all values | 0.2, 3, 4, 7.1 |
| M3 | `fp_contract` band without a rule | band and label removed; `fpMode` "precise" checked; no new cause without an owner row | 0.5 (I-L6), 7.2, 8 |
| M4 | 7.2 log/exp row loosened 7.1 for large values | row capped at absolute 1e-7 (tightened) | 7.2 |
| M5 | `{RESROOT}` unpinned, read as code input | `{RESROOT}` = fresh clone of 3190b5597 plus only the record folders; the five read files checked against 3190b5597 | 0.1, 1.2 (W-8, W-9), 3 (A2-7) |
| M6 | no W source check; CRLF breaks byte compares | fresh clone with `core.autocrlf=false` on every host, HEAD and tree hash, clean status, EOL check; record root EOL logged; compares against git bytes | 0.4, 1.2 (W-13) |
| M7 | identity not provable as written; `evidence_source_commit` excluded | identity from `{MG}`/`{WS}`/mcp `--version --json` (sourceCommit, compiler, fpMode); `evidence_source_commit` kept and asserted | 0.5, 4 (A3-2, M7 note) |
| M8 | A3 songs outside the compared folder; absent files skipped | songs copied from the folder the manifest names; missing on either side = failure; layout list before the leg; `fields_compared` > 0 | 0.9, 4 (A3-2, A3-5) |
| M9 | E26 A3 premise wrong | E26 A3/M3 not run: "not reproduced (registered-only pipeline)"; A-L2 recompute and bundle verify kept | 4 (E26), 8 |
| M10 | loopback down; Mac denies localhost; real HOME | `ip link set lo up` and loopback probe; Mac allows localhost only; fresh empty HOME per leg; E15 set pre-declared (rev 3: empty, and E15 not run off Windows) | 0.6, 4 (E15), O2-O4 |
| M11 | spend check blind on Linux/Mac; collides with paid streams | Linux/Mac: no key, network off, no wire log; Windows: spend-total exit 0 before and after; share file line check during concurrent streams | 0.7 |
| M12 | fallbacks not pinned; wrong sum type; smf limits; Store alias | three pinned stdlib scripts with sha256; double sum in file order over result lines; smf at 3190b5597 with its limit stated; `py -3 -I` on Windows | 0.2, 0.3, 4 (song rule), 6 |
| M13 | clone of the private repo needs a credential and brings holdout trees | tar of named folders with an inner sha256 index, made on Windows by the lead, holdout check 0 before packing; no clone on Linux or the Mac | 0.8 (T-1..T-5) |
| m1 | wrong line refs; heading lost; failure rules paraphrased | lines 235-263 cited; heading kept; failure rules copied verbatim; rename note after the copy | Sources, 7.1 |
| m2 | I-W1 misses subfolders; cmd `*`; line format | `ta_files.py binroot` reads every manifest line, subfolders included; run again after W | 0.5 (I-W1), 1.2 (W-15) |
| m3 | I-W3 path inside `{SRC}` | record taken with `git show 3b30d4a9b:...` into `{REPRO}` | 0.5 (I-W3) |
| m4 | Windows shell traps | cmd.exe only; absolute program paths; `ta_files.py call` for stdout, JSON params and prompts; `*` marker read; every output named | 0.3, 0.8, 6 |
| m5 | ucrtbase rule against W exactness | W stays exact; a changed ucrtbase is logged only | 0.5 (I-W2), 7.3 |
| m6 | "the analysis line" ambiguous | the last `kind: analysis` line whose args start `entry analyze` with exit 0 | 1.1 (W-2) |
| m7 | `--max-seconds` does not exist | per-call `TIMEOUT` named; a timeout the record did not have is a mismatch, "host timeout", never rerun | 4 |
| m8 | E43/E63 in loops; holdout_attributes.json | ALL40 and RUN39 (RUN38 from rev 3) written out; holdout_attributes.json never passed | header lists, 0.10, 6 (P-8) |
| m9 | P-7 needs tuning.json; prompt on argv | tuning.json read from `{SRC}` (it is in 3190b5597); prompt passed by `call --prompt`, never logged | 6 (P-7), 0.3 |
| m10 | `grep -c` under `set -e`; Windows key check proves little | `|| true` added; Windows check stated as environment only, spend proof covers the store | 0.6 |
| m11 | A1-0 pass set across OSes | expected test list frozen per OS with `ctest -N` before the leg | 2 (A1-0a), 5 |
| m12 | P-9 skips P-8 -> diff chain | P-9a rebuilds diffs from P-8 and compares them; P-9 runs on both | 6, O6 |
| m13 | Python version | logged against freeze-env 3.12.10; `toolchain_version` label, never a pass | 0.5 |
| m14 | A1-1 side effects | A1-1/A1-2/A1-3 dropped (G1) | 2 |
| m15 | `{WIRELOGS}` and `{DATA}` not enumerated | `{WIRELOGS}` removed; `{LIST}` written from committed indexes; no search under out/ | 0.7, 0.8, O7 |
| G1 | E42 class; A-L1 inputs | A-L1a = A1-0 for all 40, E42 included; S and P are CI dev fixtures | 2 |
| G2 | E26 clean-room step | E26 A3/M3 not run, labelled; A-L2 and bundle verify kept | 4 |
| G3 | 4 ULP and 1e-12 rows by hand | full-diff script with ULP and relative columns; row rules and the `stats_calls` rule written out | 7.1 |
| G4 | fp_contract | removed; closed cause list; owner row needed for any new cause | 7.2 |

## 12. Change log

- 2026-12-12, draft rev 3, item 3 (O6): `ta_paid.py diffs` added, with its rule, file formats and a hand-worked example in
  section 6.1. P-8 names its output files, and P-9a runs the script. New sha256 value in section 0.2.
- 2026-12-12, draft rev 3, item 2 (O4): E15's expected endpoint set is empty, and the frozen poller measures it only on
  Windows. E15 therefore leaves A-L3 and M-L3 with its own label, and RUN39 becomes RUN38.
- 2026-12-12, draft rev 3, item 1 (O1): section 1.1a added with the extraction rule per entry, the scratch root (W-1a, A2-1a),
  the staged root of E39 and the raw.json list. W-7 and A2-6 dropped, because E26 was never run. `ta_json.py` gained `analyze --stop`
  and `root`; `ta_files.py` gained `index`. New sha256 values in section 0.2. The new options were tested on made-up files only.
- 2026-12-09, draft rev 2 (still DRAFT, not frozen): O5, O7 and O8 closed in writing in the new section 10.1. O5: the
  run-notes operator-log line and the token check for `--timeout 600`. O7: the `{LIST}` line table and record layout,
  with values unknown before the runs marked "filled from the run notes". O8: the stage 2 n formula, with the
  per-arm 2x reading adopted (n = 30 under both readings). `{X38}` taken out of `{LIST}` and its 0.1 row marked "not
  used" under deviation item 42 (74acb434b). Pointers in 0.8, P-2 and P-12 now cite section 10.1. O1-O4 and O6 stay
  open (dev-fixture runs). The pinned scripts and their sha256 values are unchanged.
