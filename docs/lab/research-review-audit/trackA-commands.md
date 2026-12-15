# Track A: frozen command list and tolerance tables (research revision 5, 2026-12-15)

Status: **revision 5, frozen 2026-12-15 after the Linux step was accepted (ruling §257).** Revision 5 is for the Windows and Mac steps. It adds what the Linux step taught us (rulings §207, §215 to §223,
§229, §235, §237 and §257) and changes no tolerance and no pinned script. The Linux step ran under revision 4, which stays in git
(this file at 4f56a80b1, sha256 aa01686b2ce6801917f5219251b663fac02d135784623880c1d84c34040fff02 of its committed bytes). Revision 4 only corrects section 0.2, where revision 3 had the hashes of `ta_json.py` and `ta_files.py` swapped
(found by the lead). No command, script or tolerance changed. Research freezes it by naming its commit and the hashes of section 0.2. What is
still open, and which leg it blocks, is in the first table of section 10. Rev 2 answered every finding of
`trackA-commands-redteam.md` (2 blockers, 13 majors, 15 minors, gap rulings G1-G4; section 11). Rev 3 applies rulings
§179, §182, §185 and §188 and the 14 mismatches of `trackA-layout-and-mismatches.md`. Section 7 (tolerances) is unchanged.

Scope: reproduction of the RC1 exploratory record of the frozen commit `3190b5597e03c27e7654af6060f7b9c455e4675c`.
The lead runs every command. Research checks every output. This file is a plan only. For rev 3 no product program was
built or run. To fix the layout and the extraction rules, research read the code at 3190b5597 and, in MidiGenesis-out at
2dcf0545b, folder names, steps.json, attempts.jsonl, manifest.json and result.json. Research had already read some of
these results for other reviews. The tolerances were fixed on 2026-12-09, before any of that. The pinned scripts were
tested only on made-up files.

Order. Owner, 2026-12-09, relayed by the PM: "ok first reporduce on windows, then on linux, then on macos". Changed by
the owner on 2026-12-12 about 14:25 EST (deviation item 70, on main at c1101c723): "i authorize cleanup of all these
after doing a rereun in wsl. do the wsl rerun them clean them up". Linux now runs first. Only the order changed.

| Order | Part | Host and build | Status |
|---|---|---|---|
| 1 | A-L1, A-L2, A-L3 | evidence PC, Linux under WSL2 (`Ubuntu-24.04`), `linux-gcc` build of 3190b5597, no patch | items 38 and 70 on main (c1101c723). What may start when: section 10 |
| 2 | Step W: same-host recomputation | evidence PC, Windows, the frozen bin-root binaries (manifest cddd8b152) | item 40; owed, after the Linux legs are reviewed |
| 3 | M-L1, M-L2, M-L3 | owner's Mac, macOS arm64, `macos-appleclang` build of 3190b5597, no patch | item 39 / row 38 at cb74b0013; owed, after W |

Step W keeps its section number (1) because the Linux and Mac sections refer to its rules. The section order is not the
run order.

**Pinned commit for the later steps (rulings §185 and §188).** W and the Mac read code from a clone of 3190b5597, data
from MidiGenesis-out, and every document from one pinned commit. It is the first pushed commit that holds the closing
records, XC-12's claim tables, XC-13's outputs index and the frozen version of this file. It may be on the integration
branch if that branch is never rebased, squashed or force-pushed, if it later reaches main by a normal merge, and if a git
bundle of the commit is kept in MidiGenesis-out until then. The steps read it through `git archive`, `git show` or a
worktree with `core.autocrlf=false`. Files removed from main later are read from that commit. A deviation row must be on
main before its leg.

Sources (read-only):
- `rev13-reproduction-plan.md` at 44ec59b40 (sha256 2d81d5ba07ac...): equality table lines 235-252, failure rules
  lines 254-263.
- `docs/lab/paper/v2/reproduction-rules.md` at 01c45bfe0 (blob sha256 5291a33caf10...; rev 1 cited 5aa2ef90, which
  was wrong). Causes: lines 55-61.
- `docs/lab/paper/v2/rp031-stage1-commands.md` at ceccd8df3 and `rp031-report-v2.md` section 5
  (rulings §180; the older rp031-report.md is not used).
- `rulings-2026-12-10.md` §179, §182, §185, §188 and `trackA-layout-and-mismatches.md` (rev 3).
- `docs/lab/paper/experiments.md` sections 5-6.
- `scripts/experiments/frozen.json` at 3190b5597 (42 entries).
- Code at 3190b5597, read with `git show 3190b5597:<path>`: `tools/evidence/*.cpp`, `tools/evidence/entries/*.cpp`,
  `scripts/experiments/run_experiment.py`, `scripts/experiments/smf.py`, `tests/tools/real_validation.cpp`,
  `src/cli/version_cli.cpp`, `src/core/build_provenance.cpp`, `cmake/MidiGenesisCompilerFlags.cmake`.

Entry lists used below:
- **ALL40** (A-L1, M-L1): E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E13 E14 E15 E17 E26 E29 E31 E32
  E34 E35 E36 E39 E41 E42 E44 E46 E47 E48 E49 E50 E51 E52 E56 E57 E58 E59 E60 E64 E65.
- **REC36** (W, A-L2, M-L2): ALL40 less E15, E26, E32 and E44. These four have no result in the record, so the list is the
  same on every host. Their label: "no result in the record; nothing to reproduce".
- **RUN35** (A-L3, M-L3): REC36 less E52. E15, E26, E32 and E44 keep the label above. E52: "result withheld in the record;
  recomputed in A-L2 only".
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
| `{OUTREPO}`, `{OUTCOMMIT}` | Windows only: the MidiGenesis-out clone on the evidence PC, and commit 2dcf0545b. For the songs of A-L3 it is the later commit that adds them (section 10.1) |
| `{DATA}` | Windows: `{OUTREPO}`. Linux and Mac: the folder one transport tar is unpacked into: `{REPRO}/data/entries`, `{REPRO}/data/paid` or `{REPRO}/data/songs` (section 0.8) |
| `{REC}/E-NN` | the record's run output folder of entry Exx inside `{DATA}`: the folder that holds result.json, manifest.json, attempts.jsonl, steps.json, recorded/ and raw.json (if any). Located by section 0.9 |
| `{RECSONGS}/E-NN` | the record's songs folder of Exx inside `{DATA}`: the folder that manifest.json `songs.folder` names (it holds index.csv). Located by section 0.9 |
| `{RESROOT}` | a second fresh clone of 3190b5597 (I-S2 to I-S4) in which `docs/lab/engineering/rounds/round6/results/` and `evidence-release/` are replaced by those of commit 6486ee3b9 (section 1.2) |
| `{E39ROOT}` | a third fresh clone of 3190b5597 plus the 38 staged files of E39 (section 1.1a) |
| `{E41ROOT}` | a separate clone of 3190b5597, made like `{SRC}`, in which only three files have CRLF line ends: `verdicts.json` in `tests/r6/metamorphic/analyzers`, `.../engines` and `.../export`. Before use, the sha256 of each equals `$.secondary.components.<name>.sha256` in E41's recorded result.json, and `git diff --name-only` lists exactly these three. Needed on every host, because `{SRC}` has LF line ends (rulings §215, §217, §220) |
| `{X38}` | not used. Deviation item 42 (74acb434b): the frozen build reads no route to the regenerated X38 corpus, so the 11 corpus entries ran without it. It is not a record input and is not in `{LIST}` (section 10.1, O7) |
| `{RP1}`, `{RP2}`, `{RPA}` | RP-031 stage 1 outputs (`O`), stage 2 outputs (`O2`), and the stored offline analysis folder of rp031-report-v2.md section 5: the XC-13 output folder, named by the lead when it is hashed |
| `{R1}`..`{R6}` | the stored output folders of supplement blocks R-1..R-6 (ranks 1-6 of rc1-supplement-spend-plan.md at 943095e2f) |
| `{REPRO}` | `repro/<part>/<utc>/`, a new empty folder per part and attempt, outside every repository and outside `{DATA}` |
| `{HOME}` | `{REPRO}/<leg>/home`, a new empty folder per leg (Linux and Mac) |

### 0.2 Pinned scripts

Three short standard-library Python files and two folder lists in `docs/lab/research-review-audit/trackA-scripts/`. They replace every
fallback of rev 1 (P-1, P-2, P-12, A3-3) and add the checks the red team asked for. Their text is committed with this
file. Each prints its usage when run with no argument.

| File | sha256 (committed LF bytes, draft rev 3) | Used for |
|---|---|---|
| `ta_json.py` | `36fe8cfe5d1170a7b22e57d6b4dfa0b05becb9ef0bc2eb151648bc29a7b50324` | B2 extraction (`record`, `analyze`, `analyze --stop`), scratch root (`root`), B1 strip (`strip`), full diff (`diff`) |
| `ta_files.py` | `7b3d92ee5f59f4cf40191c96cfc14d9854238a51f2d2128bfd5430f1251a8af1` | bin-root check, EOL check, transport tar (`pack`, `unpack`) and its repeat check (`index`), song check with smf, wire-log check, `call` |
| `ta_paid.py` | `c3d4a28430ce30abdd4d332f256a98c054d60ed868cd697b6121f134101e2422` | P-1 totals, P-2 provenance, share-file check, P-9a differences (`diffs`), P-12 room rule |
| `list-entries.txt` | `43597e4362b39405c547424d8be290bfc1d6d2174cca84a31136a842f1270b63` | `{LIST}` of the offline entries: 37 folders (REC36, and E32 as an input of E39) |
| `list-paid.txt` | `fdb640bc277e437a297586190649763f240a3af8691139fbb428539fc428c715` | `{LIST}` of the paid part: 219 folders |

```
TS-1  git -c core.autocrlf=false -C <research checkout> archive <freeze commit of this file> docs/lab/research-review-audit/trackA-scripts > {REPRO}/ts.tar
      then unpack ts.tar into {TS} (tar -xf; on Windows the System32 tar.exe)
TS-2  cmake -E sha256sum {TS}/ta_json.py {TS}/ta_files.py {TS}/ta_paid.py {TS}/list-entries.txt {TS}/list-paid.txt > {REPRO}/ts-sha256.txt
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
I-S2  all:      git -c core.autocrlf=false clone --no-checkout {REPRO}/src.bundle {SRC}
                git -C {SRC} config core.autocrlf false
                git -C {SRC} fetch {REPRO}/src.bundle refs/repro/3190b5597:refs/repro/3190b5597
                git -C {SRC} bundle verify {REPRO}/src.bundle
                git -C {SRC} checkout --detach 3190b5597e03c27e7654af6060f7b9c455e4675c
                git -C {SRC} update-ref refs/heads/main 3190b5597e03c27e7654af6060f7b9c455e4675c
      (the bundle holds only refs/repro/3190b5597, which a clone does not fetch; `bundle verify` needs a repository.
      The same lines make {RESROOT}, {E39ROOT} and {E41ROOT}.
      The name `main` is needed because `build-freeze --check-only` uses it when no commit is given; without it
      `research.r7_evidence_slim` and `evidence.r6_fz01_freeze_tools` fail in A-L1 and M-L1, rulings §207)
I-S3  git -C {SRC} rev-parse HEAD HEAD^{tree} > {REPRO}/src-identity.txt
      (must print 3190b5597e03c27e7654af6060f7b9c455e4675c and tree f6648b7dab9120eec5b78bcb8f6471346745ac63)
I-S4  git -C {SRC} status --porcelain --ignored -- . ":(exclude,icase)*holdout*"   (empty)
      git -C {SRC} diff --quiet -- . ":(exclude,icase)*holdout*"                     (exit 0)
      After a leg, {SRC} may also hold ignored `__pycache__` folders and, after A-L3 or M-L3, `out/`, where the runs
      write their songs. Nothing else is allowed, and no tracked file may change.
I-S5  git -C {SRC} ls-files --eol -- . ":(exclude,icase)*holdout*" > {REPRO}/eol.txt
      grep -v 'attr/text eol=crlf' {REPRO}/eol.txt > {REPRO}/eol-checked.txt
        (Windows: findstr /v /c:"attr/text eol=crlf" {REPRO}/eol.txt > {REPRO}/eol-checked.txt)
      {PY} {TS}/ta_files.py eol {REPRO}/eol-checked.txt     (ok: work tree bytes equal the committed bytes)
      The lines left out are the files that .gitattributes sets to CRLF on purpose: 145 with i/lf w/crlf and 1 with
      i/none w/none. Both counts are checked on every host:
        grep 'attr/text eol=crlf' {REPRO}/eol.txt | awk '{print $1,$2}' | sort | uniq -c
        (Windows: findstr /c:"attr/text eol=crlf" {REPRO}/eol.txt | find /c "w/crlf", and again with "w/none")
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
I-L3  Linux, in `wsl.exe -d Ubuntu-24.04`, from {SRC}. Qt is in the user's home, which CMake does not search:
        env -i HOME=$HOME PATH=/usr/local/bin:/usr/bin:/bin LANG=C.UTF-8 QT_QPA_PLATFORM=offscreen \
          CMAKE_PREFIX_PATH=$HOME/Qt/6.8.3/gcc_64 cmake --preset linux-gcc
        (same env -i list) nice -n 10 cmake --build --preset linux-gcc-release -j 6
      Mac: the same form, with CMAKE_PREFIX_PATH set to the Mac's own Qt folder (logged) and the presets
        macos-appleclang and macos-appleclang-release
      (full logs kept; any change to a source, preset or CMake file = "not reproduced (platform patch needed)" for
      every leg of that part; I-S4 runs again after the build and may list only the build folder)
I-L4  toolchain.txt: { uname -a; cat /etc/os-release; gcc --version; g++ --version; ldd --version | head -1;
      cmake --version; ninja --version; $HOME/Qt/6.8.3/gcc_64/bin/qtpaths6 --qt-version; python3 -I --version; }
      > {REPRO}/toolchain.txt
      Mac: { uname -a; sw_vers; clang --version; xcrun --show-sdk-version; cmake --version; ninja --version;
      <the same Qt folder>/bin/qtpaths6 --qt-version; python3 -I --version; } > {REPRO}/toolchain.txt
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

Python: the record's analysis steps ran in CPython 3.12.10 (freeze-env). The host version is logged (TS-3, I-L4).
Linux has 3.12.3. If it differs, every difference of that part is reported with the label `toolchain_version`. That label never makes a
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

Each host proves zero spend in its own way. Every leg saves, in its own folder and with a hash list: the key count, the number of
entries in HOME, the exact command line, the interface lists and the `nowire` result. A check that was only printed counts as missing
(rulings §213).

Every leg on every host also has a custody check on the evidence PC: copy and hash, right before and right after it, each ledger file
that `spend-total` reads (the key ledgers and both share files). While no paid stream runs, the hashes must be equal (rulings §207).

- **Windows, each leg of every part** (for a Mac leg the hash check above replaces S-1 to S-5):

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

Four inputs are made on the evidence PC, each when its leg needs it:

| Input | Made from | Needed by |
|---|---|---|
| `inputs-entries.tar` | `list-entries.txt` at 2dcf0545b | A-L2 per entry, A-L3, M-L2, M-L3 |
| `inputs-paid.tar` | `list-paid.txt` at 2dcf0545b; `{RPA}` = `rc1/round-level/xc13` and `rc1/round-level/xc13-tables-20261212T151907` at 7f0a854c2 | paid part |
| `inputs-songs.tar` | `list-songs.txt`, written when the lead has committed the songs (section 10.1) | A-L3, M-L3 |
| `records.tar` | results/ and evidence-release/ of commit 6486ee3b9 | round-level part |

Beside the paid tar, with its own hash in the part log: `rc1-supp/operator-binary.log` (sha256
f20dde40d25936fc9b22b9044c6b099e4b81b9a8cf7be16e17a24e45f3d76957), which P-2 reads and which lies in no listed folder. `rp031/stage2` stays at
2dcf0545b. Its `drivers/` folder was added by d038be836 and is the one allowed extra in H-3; no step reads it (rulings §207).

`{LIST}` below is the list of the tar being made: one folder per line, relative to `{OUTREPO}`. W reads the same folders in
`{OUTREPO}` directly. In both committed lists no folder name, and no file name below those folders, holds the word
"holdout" (counted from the commit's file names on 2026-12-12).

On the evidence PC (Windows), by the lead, before each part:

```
H-1  git -C {OUTREPO} cat-file -e {OUTCOMMIT}   (the commit is present; HEAD may be later, and is logged)
H-2  per entry folder: cmake -E sha256sum <f>/result.json <f>/manifest.json   = the columns "result.json sha256" and
     "MANIFEST sha256" of experiments.md section 5.3 (that second column holds the hash of manifest.json)
H-3  per folder <f> of {LIST}, with GIT_OPTIONAL_LOCKS=0:
       git -C {OUTREPO} diff --quiet {OUTCOMMIT} -- <f>            (exit 0: every tracked file equals the commit)
       git -C {OUTREPO} ls-files --others -- <f>                   (prints nothing: no file that the commit lacks)
H-3b {EV} bundle verify <bundle.zip>, for each entry folder that has one beside it (not E39-r3 and E51-r2).
     E03-r2 and E06-r2: the local bundle.zip, or the stored parts joined in name order; its hash must equal the file
     bundle.zip.sha256 beside it
H-4  per songs folder: {PY} {TS}/ta_files.py songs <f> <f>         (each listed file equals its index.csv sha256), and
     the sha256 of index.csv = `songs.index_sha256` of the entry's manifest.json
T-1  {PY} {TS}/ta_files.py pack {OUTREPO} {LIST} {REPRO}/<input>.tar
     (checks every folder name for "holdout" before opening any folder, then every file path; prints
     "holdout paths: 0" before it writes anything; refuses links; writes TRACKA-INDEX.sha256 inside the tar)
T-1r git -C C:/GIT/MidiGenesis archive --format=tar -o {REPRO}/records.tar 6486ee3b9
       docs/lab/engineering/rounds/round6/results docs/lab/engineering/rounds/round6/evidence-release
       ":(exclude,icase)*holdout*"                                 (167 files)
T-2  each tar's sha256 into the part log
```

No record folder holds a MANIFEST.sha256, so rev 2's H-2 and H-3 could not run. A bundle stores a canonical copy without
times and paths, so its inner hashes do not replace H-2. No compared step reads a bundle.

Linux and Mac, before the first leg:

```
T-3  copy the tars, ts.tar (TS-1) and src.bundle (I-S1) locally (Linux: cp from /mnt/c into ext4; Mac: a USB
     disk, or a local copy before the network is turned off); log the sha256 of each
T-4  unpack ts.tar into {TS} and run TS-2 (hashes as in section 0.2), then per input tar, into its own folder:
     {PY} {TS}/ta_files.py unpack <input>.tar <T-2 sha256> {REPRO}/data/<entries|paid|songs>
     (checks the tar sha256, refuses any member that is not a regular file or has an unsafe name, then checks every
     file against TRACKA-INDEX.sha256). records.tar is checked by its sha256 only, then unpacked in W-8 / A2-7
T-5  H-2 on the unpacked entry folders, H-4 on the unpacked songs folders
```

No clone of MidiGenesis-out and no token on Linux or the Mac. After every leg the inputs are checked again: H-3 and H-4
on Windows, and `{PY} {TS}/ta_files.py index {REPRO}/data/<...>` (H-5) on Linux and the Mac. Any difference is a custody
failure, reported to the PM at once. The custody copy in MidiGenesis-out is the reference.

### 0.9 Record layout check (before the first leg of each part)

The lead and research checked the layout against the stored folders (`trackA-layout-and-mismatches.md` section 1, and
section 10.1 here). Before the first leg of a part, the lead confirms for each entry of that leg's list:

- the folder of section 10.1 exists and holds result.json, manifest.json, attempts.jsonl and steps.json;
- recorded/index.jsonl is there, except for E39, E56, E57 and E58, which made no studio call;
- raw.json is there for E02, E10, E17, E29, E47 and E50, and for no other entry;
- H-2 holds. Research ran this comparison once for all 38 results on 2026-12-12: all equal.

A missing file stops that entry, and it is reported as a record finding.

### 0.10 Excluded in every part

- E43 and E63: registered not_run, holdout sealed. Label: "not run in the record; nothing to reproduce". No command.
  A-L1 and M-L1 leave out their tests as well (section 2).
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

### 1.1 Per entry (REC36)

The record's result.json is the analysis result plus 13 keys the runner sets (`run.cpp` finishWith `addOrder`:
schema, entry, entry_sha256, mode, of_record, weight, family, moves, support_rule, exclusions, paper_consequence,
margin; and `fallback_used` from `run_render.cpp` finish()). The runner overwrites a key of that name in the analysis
result. The analysis result itself is `.result.result` of the `entry analyze --json` envelope
(`run_experiment.py:654-659`, `cli.cpp:59`, `entry.cpp:176-185`). Rule B2: candidate = that object less the 13 keys;
reference = the record result.json less the same 13 keys. Both are written in one canonical form by `ta_json.py`.

```
W-1  cmake -E copy_directory {REC}/E-NN {REPRO}/W/E-NN/scratch
W-1a set the scratch's root (section 1.1a): {E41ROOT} for E41, {E39ROOT} for E39, {SRC} for the others. Then do the root
     check of section 1.1b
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

- Rule B2 rests on the source reading of section 1.1a, because Linux now runs before W. W-4 tests it later on the same
  host. If W-4 is not byte-equal for an entry, that is a W finding, and research looks again at that entry's A-L2 verdict.
- `entry analyze` writes raw.json into its run folder, so it only ever gets the scratch copy.
- Which entries follow W-2 to W-5 unchanged, and what is done for the others, is fixed in the next section.

### 1.1b Root check (every part; rulings §217, §220, §221, §229)

E05, E06, E10, E15, E17, E34, E41, E42, E47, E48, E51 and E60 read `root` from their own steps.json, not from `--root`. (E43 does too; it is
sealed and has no command.) In every leg the root is checked before the analysis, or as soon as the run has written the file, and the
output of the check is saved.

- The right root is `{E41ROOT}` for E41 and `{SRC}` for the others. For E41, `--root` is `{E41ROOT}` as well, and the three files are hashed
  under exactly the path read back, before and after the run.
- **A relative root is resolved before it is compared**, from the folder the run started in, links included. E05 and E10 write
  `../../src`. The first check on Linux compared the text and stopped both entries although the folder was right.
- A wrong root stops the entry before its analysis. The check is first shown to accept a right root, absolute and relative, and to stop a
  wrong one, on made-up folders.
- An entry that our own check stops by mistake has no result. Research must allow a second attempt in writing. It gets its own folder and the label "stopped by
  our own check; second attempt".

### 1.1a Extraction rule per entry (closes O1; the same in W, A-L2 and M-L2)

Read on 2026-12-12 in every `scripts/experiments/eNN/analysis.py` and in the runner (`tools/evidence/run.cpp:655-760`,
`run_render.cpp` finish()) at 3190b5597, and compared with the last analysis line of each recorded attempts.jsonl.

**What the runner does with an analysis result.** It sets the 13 keys of section 1.1 and changes nothing else, or it
replaces the whole result with `{"outcome": "not_run", "reason": ...}`. It replaces it in five cases: a refused check before the
run, an exception in the analysis, a technical failure, too few clusters for a checked method, and an invalid result. In a replaced
result the analysis output is not in the record, so W-4's comparison does not apply.

| Rule | Entries | What is compared |
|---|---|---|
| **Default** | E01 E02 E03 E04 E05 E06 E07 E08 E09 E10 E11 E13 E14 E17 E29 E31 E34 E35 E36 E42 E46 E47 E48 E49 E50 E51 E57 E59 E60 E64 E65 (31) | analysis.py returns the full `entry analyze` result unchanged. W-1 to W-5 as written. E04 and E50 also have earlier lines with `--stage` or `entry step`; only the last line counts. E13, E14, E29, E31, E35, E46, E51 and E57 are not_estimable in the record; they are compared in full like the others |
| **Staged root** | E39 | as default, but with `--root {E39ROOT}` instead of `{SRC}` (below). The scratch's `frozen-beside.json` is also compared with the record's |
| **Root with the recorded line ends** | E41 | as default, but with `{E41ROOT}` both in the scratch's steps.json and in `--root`. With `{SRC}`, three recorded input hashes differ (`input_drift`; rulings §217, §220) |
| **Stop object** | E56 E58 | analysis.py returned the `stop` object of `--stage plan`. Run that recorded line, then `ta_json.py analyze <analyze.json> <out> --stop`, and compare as in W-4. The reason text names 14 recorded sources absent from the checkout: `{SRC}` must not hold them either |
| **Withheld result** | E52 | record: not_run, `method_not_validated: cluster_bootstrap_ci below 12 clusters`. Run the line and print only the cluster counts (command below): every count must be 10, as in the record's `cluster_count` check. 10 is below the validated minimum of 12, so the recomputed outcome is the same refusal. The withheld estimate in that file is never opened, printed, compared or reported |
| **No result in the record** | E15 E26 E32 E44 | no command (rulings §188). E15: its attempts ended without a result.json. E26: never run. E32: the analysis stopped with an error (last line exit 1); the last line with exit 0 is `--stage route`, not the analysis. E44: the analysis ended at the runner's 900 s limit; a recompute that finished would be a new output. The later folders `E32-r3-analysis` and `E44-r2-analysis` are separate analyses and not inputs |

E43 and E63 stay as in section 0.10.

**Run before W-2 and A2-2, for every entry: set the root in the scratch copy.** 14 recorded steps.json files hold the path of the
Windows worktree the record ran in (E05 E06 E10 E13 E14 E17 E34 E41 E42 E47 E48 E51 E60, and E15, which is not recomputed), and the analysis of 11
of them reads repository files through that path, not through `--root`. On Linux and the Mac these would fail with a missing file. On
Windows they would read the old worktree, not `{SRC}`, and fail once it is removed. Only the scratch copy is changed:

```
W-1a  {PY} {TS}/ta_json.py root {REPRO}/W/E-NN/scratch/steps.json {SRC}     (prints the old and new value, or "unchanged")
      (E41: {E41ROOT} in place of {SRC})
```

The record's steps.json is never changed. No result.json holds an absolute path, so the change cannot appear in a compared value.
The envelope hash of W-3 covers the result and the list of files read, so W-3 can differ for this reason alone.

**`{E39ROOT}`, on every host and in every leg (W-2, A2-2, A3-1, M-L2, M-L3).** E39 reads the results of 16 other entries
under `--root`. The run of record had them staged there (`rc1/offline/E39-r3-staging.log`); with a plain `{SRC}` all its
primaries would be not_run. `{E39ROOT}` is made once per host: a fresh clone of 3190b5597 (I-S2 to I-S4) plus, in
`docs/lab/engineering/rounds/round6/results/E-NN/`, the record's result.json, manifest.json and, where it exists, raw.json
of E02 E03 E04 E05 E06 E08 E10 E17 E29 E31 E32 E47 E50 E52 E57 E59. That is 38 files, copied from the entry folders (so
list-entries.txt also holds E32), each equal to its sha256 in the staging log. The family table must be absent, as in the
record. `{RESROOT}` cannot be used: its results/ folders hold no raw.json, so E39 would skip every primary.

**E52, cluster counts only:**

```
{PY} -c "import json,sys; print(json.load(open(sys.argv[1],'rb'))['result']['cluster_bootstraps'])" {REPRO}/<leg>/E-52/analyze.json
```

**raw.json** is in the record for E02, E10, E17, E29, E47 and E50 only. For every other entry W-5 expects none on either side.

`{REPRO}` must never lie inside `{SRC}`: E50 records item paths relative to the root when they are under it.

### 1.2 Round-level numbers

```
W-8   {RESROOT}: second fresh clone of 3190b5597 (I-S2..I-S4); delete its results/ and evidence-release/ folders under
      docs/lab/engineering/rounds/round6/, then unpack records.tar (T-1r, commit 6486ee3b9) into it
W-9   for p in docs/lab/round6/experiments-r6.md scripts/experiments/frozen.json docs/lab/round6/inventory.md
      docs/lab/engineering/rounds/round6/claim-table-rules.md scripts/experiments/evidence_registry.json:
      git -C {RESROOT} diff --quiet 3190b5597 -- <p>  and  git -C {RESROOT} status --porcelain -- <p>   (both empty)
      (the files `claims`, `tables` and `results` read under --root, `claims.cpp:77-82`, `:150-156`, `experiments.h:16-17`,
      `entries.h:15-16`: always the 3190b5597 bytes, never a later commit)
W-10  {EV} claims holm  --root {RESROOT} --out {REPRO}/W/release
W-11  {EV} claims table --root {RESROOT} --out {REPRO}/W/release
W-12  {EV} tables render --root {RESROOT} --out {REPRO}/W/release/tables --family-table {REPRO}/W/release/family-table.json
W-13  cmake -E compare_files <each file of {REPRO}/W/release> <XC-12's stored output file of the same name>
      (evidence-release/ at 6486ee3b9 holds no claim table, family table or rendered table, so XC-12's output folder is
      the reference. The lead names it with its hashes first: open item O10. Never read from a CRLF working tree)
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
A1-0a ctest --preset linux-gcc-release -N -R "^(evidence|research)\." -E "^research\.(r6|r7_equiv)_e(43|63)"
        > {REPRO}/A-L1/expected-tests.txt
      (written before the leg; research checks that it lists, for each of ALL40, that entry's `research.r7_equiv_eNN`
      harness or the entry's own named equivalence test, E42 with research.r7_equiv_e42 and its failing-verdict test)
A1-0c grep -c -i -E "e(43|63)([^0-9]|$)" {REPRO}/A-L1/expected-tests.txt
      (must print 0 before any test starts. If not, the -E filter is widened in both commands and A1-0a runs again)
A1-0b ctest --preset linux-gcc-release --timeout 900 -R "^(evidence|research)\."
        -E "^research\.(r6|r7_equiv)_e(43|63)" --output-junit {REPRO}/A-L1/ctest.xml
      (inside N-L1)
```

- E43 and E63 tests are left out (rulings §188). The report names the filter.
- Pass rule: every test in expected-tests.txt passes. A test in the gate MG-963/20261209T200610Z test-release log
  that is not registered on Linux is named with its reason (for example Windows-only); it is not a failure.
- A-L1 failures are reported before A-L2 starts. A-L2 still runs.

## 3. A-L2: recompute every reported number on Linux from the stored outputs

Inputs: section 0.8 (REC36, RP-031 stage 1 and 2, R-1..R-6). No provider call. Three parts, which may start at different
times (section 10): per entry A2-1 to A2-5, round level A2-7 to A2-12, and the paid part of section 6.

```
A2-1  cp -a {REC}/E-NN {REPRO}/A-L2/E-NN/scratch
A2-1a {PY} {TS}/ta_json.py root {REPRO}/A-L2/E-NN/scratch/steps.json {SRC}      (section 1.1a; {E41ROOT} for E41; then 1.1b)
A2-2  {PY} {TS}/ta_files.py call --out {REPRO}/A-L2/E-NN/analyze.json -- {LBIN}/mg_evidence entry analyze --entry Exx
        --run {REPRO}/A-L2/E-NN/scratch --mode registered --root {SRC} [recorded --stage/--code] --json
      (the args are chosen as in W-2; E39 uses --root {E39ROOT}, E41 --root {E41ROOT}; E52, E56 and E58 follow
      section 1.1a; the list is REC36)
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
A2-7  {RESROOT} as W-8 and W-9 (second fresh clone from the bundle, then records.tar)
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

## 4. A-L3: offline re-execution on Linux (RUN35)

```
A3-1  {LBIN}/mg_evidence run --entry Exx --dev-bin {LBIN} --root {SRC} --out {REPRO}/A-L3/E-NN
      (E39: --root {E39ROOT}; E41: --root {E41ROOT}. Started through the root watcher of section 1.1b)
      (no --seeds: the default seeds are the fixture manifest's run_seeds, as in the record; no --dry-run, no --mock)
A3-2  build two compare folders:
      {PY} {TS}/ta_json.py strip {REC}/E-NN/result.json      {REPRO}/A-L3/E-NN/cmp/ref/result.json --mode registered --of-record true
      {PY} {TS}/ta_json.py strip {REPRO}/A-L3/E-NN/result.json {REPRO}/A-L3/E-NN/cmp/new/result.json --mode dry --of-record false
      {PY} {TS}/ta_json.py strip {REC}/E-NN/manifest.json    .../cmp/ref/manifest.json --mode registered --of-record true --commit 3190b5597e03c27e7654af6060f7b9c455e4675c
      {PY} {TS}/ta_json.py strip {REPRO}/A-L3/E-NN/manifest.json .../cmp/new/manifest.json --mode dry --of-record false --commit 3190b5597e03c27e7654af6060f7b9c455e4675c
      cp raw.json of each side into cmp/ref and cmp/new when present (present on one side only = failure)
      cp -a {RECSONGS}/E-NN .../cmp/ref/songs
      cp -a <the folder that the new manifest.json `songs.folder` names, under {SRC}> .../cmp/new/songs
      (songs: only the RUN35 entries in the songs table of section 10.1)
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
- **Copied plans (.mgl) in the songs folders.** They are input copies, not program output. The record ran in a checkout with CRLF line
  ends. Each .mgl must be equal as bytes or after CRLF is replaced by LF; the three counts are reported, and one different file goes to
  research before any label (rulings §223). A differing value in result.json or raw.json is judged on its own.
- **Song source.** The record's songs folders must be complete and committed in MidiGenesis-out first (section 10.1, O9).
  The copies now in `rc1/offline/exec2-experiments` cover E02, E03, E17, E31 and E32 only. The E02 copy is incomplete (345
  of 600) and is never used.
- **E01.** `--dev-bin` uses one folder for all three build configurations, so on Linux "core-release" and "fp-fast-probe"
  would be the normal build again. Only the release, release-repeat and perturbation arms are compared, with the songs.
  The other two arms are labelled "not reproduced (no such build)", and a printed outcome or count that needs one of them is never quoted. E01's primary compares two builds, so the primary is
  "not reproduced" too. `equiv compare` can therefore report E01 as different; research judges its leaves one by one from
  the A3-4 diff.
- **E15, E26, E32, E44, E52** are not run in A-L3 (rulings §188): the record holds no result to compare with, or a
  withheld one.
- **Order.** RUN35 in matrix order. E06, E29, E41, E46 and E49 run last, in one quiet stretch with no other load. The processor load is
  recorded every 10 seconds, and a build or test program seen during an entry is named beside that entry (rulings §237).
- **E08.** Its secondary counts of finished work depend on the speed of the computer. The primary is compared under section 7; the
  time-dependent counts are listed with both values (rulings §235).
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

  The record also holds no E15 result to compare with, so the label is "no result in the record; nothing to reproduce".
  The project's own tests treat E15 the same way: `tests/windows_only.cmake`
  disables `research.r6_e15_entry_1` to `_4` and `research.r7_equiv_e15` off Windows, so A1-0a lists them as disabled,
  with that reason. This is not an A-L1 failure.
- **Commands that cannot be used on Linux at 3190b5597.** `mg_evidence reproduce --build-dir ... --track B`,
  `run-all --bin-root` and `run --bin-root` check the build against evidence-build.json (compiler
  `MSVC 19.51.36260.0`), so a GCC build gets `wrong_build`. They are not used. Nothing is patched.
- **E26 (ruling G2).** A dry run runs no arm (`e26/analysis.py:10-11`, `entries/e26.cpp:346`), and arms A and
  A_repeat need `run-all --bin-root`. A3-1 is not run for E26. Label: "not reproduced (registered-only pipeline: a dry
  run runs no arm; arms need --bin-root)" in rev 2. It was never run in the record either, so its label is now "no result
  in the record; nothing to reproduce", and A-L2 has nothing to recompute. No patch, and no
  `windows-msvc` configure on Linux or the Mac.

## 5. macOS: M-L1, M-L2, M-L3; item 39 at cb74b0013

Label: "A-ind (macOS arm64): independent host, cross-platform, same project team". Build: preset `macos-appleclang`,
build preset `macos-appleclang-release`, at 3190b5597, no patch (I-S1..I-S5, I-L3..I-L6). Network, HOME and spend:
sections 0.6 and 0.7. Inputs: section 0.8 (tar, no clone, no key).

| Mac leg | Same as | Commands |
|---|---|---|
| M-L1 | A-L1 | A1-0a to A1-0c, the same E43 and E63 filter, with `ctest --preset macos-appleclang-release`, its own expected-tests.txt; compared with the gate log and with A-L1 as in section 2 |
| M-L2 | A-L2 | A2-1..A2-12 for REC36, E39 with its own `{E39ROOT}`, E41 with its own `{E41ROOT}`, and P-1..P-12, with `{MBIN}` |
| M-L3 | A-L3 | A3-1..A3-5 for RUN35 with `{MBIN}` (`python3 -I`), the same E01, E08, E15, E26, E39, E41, .mgl, root-check, timeout and quiet-stretch rules |

Comparisons on the Mac use the **cross-architecture table** (section 7.2), not 7.1. The record (Windows) stays the
reference. Mac results are never pooled with Linux or with the record. The tool's `within_tolerance` is a first pass
only; research judges every non-identical value from the `ta_json.py diff` output under 7.2 (section 8).

## 6. Paid outputs: recompute only (W, A-L2, M-L2)

Order: after research's last evidence line. Inputs: `{RP1}`, `{RP2}`, `{RPA}`, `{R1}`..`{R6}`. Steps follow
rp031-report-v2.md section 5. `{OUT}` = `{REPRO}/<leg>/paid`. Every program call below runs through
`{PY} {TS}/ta_files.py call --out <file> -- ...`; the `--out` file is the output named.

```
P-1   cost totals, per wire.jsonl:  {PY} {TS}/ta_paid.py totals <wire.jsonl> --against <that run's result.json>
      (the wireLogTotals() rule of real_validation.cpp:566-622: result lines only, charged_usd summed as a double in
      file order; integers exact, charged_usd the same double, printed with repr; wall_ms_sum not compared)
P-2   provenance (C2):  {PY} {TS}/ta_paid.py provenance <wire.jsonl> <that run's result.json>
      (dispatch models = {claude-opus-5-5}; summary model claude-opus-5-5; effort = the effort registered for the line:
      `low` for R2-A-low and R4-Clow-P001 to P030, `high` for R2-A-high, R2-A-high-n6 and R4-Chigh-P001 to P030, and
      `medium` for every other folder. The script expects `medium` everywhere: for the 63 low and high folders it prints
      one FAIL line about the effort and exits 1, and that line is read against this list. Any other FAIL line is a
      mismatch. Timeout 600 is not stored
      in the wire log or the summary: it is checked from the recorded command line in the run notes, section 10.1 O5)
P-3   {WS} studio mgl validate --mgl <plan.mgl> --json                         -> {OUT}/<cell>/validate.json
P-4   {MG} mgl compile <plan.mgl> --out {OUT}/<cell>/s<seed>.mid --seed <seed>   (seeds 1-5)
P-5   {PY} {TS}/ta_files.py songs <stored songs folder> <a folder holding the P-4 songs and an index.csv built from them>
        --smf {SRC}/scripts/experiments/smf.py
      (or, per file, cmake -E sha256sum compared with the stored realised song in {RPA}; a byte difference gets the
      A3-5 note-level check)
P-6   {WS} studio lab rank --pool <pool dir> --ranker composite --json             -> {OUT}/<brief>/rank.json   (arm D and rank 5 / D2)
      (the exit codes of R5-D2 are in rc1-supp/R5-D2-rank/rank-run.log, the last line per brief, not in rank.json. Ten
      briefs have an empty pool and exit 5 in the record)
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
      the part log before the leg
```

- P-8: the attribute files are equal except `revision`, a new id on every call that carries no result (rulings §221).
- P-9 to P-11: the record has no per-protocol test of C against B, because B has no value. The stored `optional-bootstrap-*.params.json` files have
  no stored output, so P-11 has nothing to compare them with.
- Every P output is compared with the stored file of the same step: JSON by `ta_json.py diff` (exact on W; section 7
  on Linux and the Mac), .mid by sha256 then the note-level check. The supplement blocks R-1..R-6 use the same steps
  for their arms.
- No paid line is re-run. No checkpoint is replayed. `real_validation` is used only for `spend-total`.

### 6.1 The per-brief differences of P-9a (closes O6)

Rule, from rp031-report-v2.md section 5 (steps 5, 8, 9 and 12) and rulings §182:

1. `cells.csv` has the columns `brief,arm,status`, one row per brief P001 to P030 and arm. The stored file lists the arms A, B, C, D, C2, A2, A3 and A4 (240 rows). The status is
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
| not reproduced (reason) | `library_unspecified` (call named), platform patch needed, no such build (E01's core-release and fp-fast-probe arms and its primary, A-L3/M-L3), audio scope |
| no result in the record; nothing to reproduce | E15, E26, E32, E44, in every leg except A-L1 and M-L1 |
| result withheld in the record; recomputed in A-L2 only | E52 in A-L3 and M-L3 |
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

1. Before each part: the deviation row exists on main (Linux: item 38 / row 37 at 8d24fd057 and item 70 at c1101c723;
   W: item 40 / row 39 at eaaf3d76d; Mac: item 39 / row 38 at cb74b0013). This file's tables and script hashes are unchanged since freeze.
   `{LIST}` has no holdout path. The 0.9 layout list is checked. Every item
   that section 10 says blocks the leg is closed.
2. Identity: TS-1..TS-3, I-S1..I-S6, I-W1..I-W4 or I-L3..I-L6 as listed. No patch. Toolchain and Python logged.
   Binary sha256 logged, not compared.
3. Custody: H-1..H-4 and T-1..T-5 before every leg, and H-3, H-4 or H-5 after it. Spend proof of 0.7 for every leg. Network and
   loopback logs (Linux), interface logs and sandbox profile (Mac).
4. Coverage: one row per entry of ALL40 in every report. Verdicts for REC36 in W, A-L2 and M-L2, and for RUN35 in A-L3
   and M-L3; every other entry shows its label. E43 and E63 as not run; every P step for RP-031 and R-1..R-6.
5. Each difference: from the full diff, its table row, its class, exactly one cause; for `float_order` the
   higher-precision recomputation; for the 4 ULP and derived-statistics rows the `stats_calls` input.
6. Every fallback is one of the pinned scripts with its listed sha256. No other script is used.
7. No step reruns to remove a mismatch, except one `input_drift` rerun on the correct inputs.
8. Order: the Linux legs first (item 70), then W, then the Mac. A-L2 per entry is reviewed before A-L3 starts. Nothing on
   the closeout checklist's hold list is removed before research has reviewed the Linux result.

## 10. Open items

**What blocks which leg (2026-12-12, revision 3).**

| Leg | May start when | Still open |
|---|---|---|
| Clone, build, A-L1 | now; item 70 is on main | nothing. A1-0c must print 0. O2's other form is used only if a test fails because of uid 0 |
| A-L2 per entry (A2-1 to A2-5) | this file's commit and hashes are named as frozen; H-1 to H-3b, T-1 to T-5 and section 0.9 hold | nothing else |
| A-L2 round level (A2-7 to A2-12) | XC-12's output folder, commit and hashes are named | O10 |
| Paid P-1, P-2, P-12 | with A-L2 per entry | the operator-log file of R-1 to R-6 for P-2's timeout check (O5), named by the lead |
| Paid P-3 to P-11 | XC-13's outputs are stored and hashed | O11 |
| A-L3 | A-L2 per entry is reviewed | O9 and O12 |
| W | the Linux legs are reviewed | the pinned commit |
| M-L1 to M-L3 | W is reviewed | O3, the Mac's Qt folder, the pinned commit |

| Id | Open item | Who closes it |
|---|---|---|
| O9 | The complete songs folders of E01, E02, E04, E07, E10, E29, E59, E64 and E65 are committed in MidiGenesis-out. Then `list-songs.txt` is written (these, with E03, E17 and E31), its sha256 is added to section 0.2, and the commit is named | lead |
| O10 | The folder and hashes of XC-12's holm, claims-table and rendered-table outputs, the reference of W-13 and A2-11 | lead |
| O11 | `{RPA}`, the XC-13 output folder; its stored difference files must have the form of section 6.1 point 5 | lead |
| O12 | Which manifest.json fields A3-3 judges. A Linux manifest must differ from the record in its compiler, preset, binary hashes, driving commit, run environment, run id, checks and recorded-input hash. Proposal: those fields, reuse_key and the songs folder name are logged, not judged. These must be equal: entry, entry_sha256, evidence_source_commit, seeds, the fixture and rules hashes, runner and engine version, methods, outcome, exclusions, exit_code, studio_calls, support_rule and songs.count | research, before A-L3 |

**The items of revision 2.**


"To confirm on a dev fixture" means: run the named step once on development inputs (never record data, never the
holdout), show the result to research, and record the outcome here. A-L1 itself confirms O2, and M-L1 itself confirms
O3, so neither holds up the freeze.

| Id | Item | How it closes |
|---|---|---|
| O1 | B2 rule per entry: field names are confirmed from the source (section 1.1). Rev 2 left open whether each analysis.py returns the `entry analyze` result unchanged, and which entries end early | **closed by reading the source (2026-12-12)**, as rulings §185 allows: section 1.1a gives the rule per entry. No program was run, so the dev-fixture run of rev 2 is replaced, not done |
| O2 | N-L1 runs as uid 0 inside the namespace (`--map-root-user`); a test that checks an unwritable folder may fail only for that reason | to confirm on a dev fixture: A1-0b itself under N-L1. If a test fails only for uid 0, use `unshare --net --map-root-user -- sh -c 'ip link set lo up && exec unshare --user --map-user=<outer uid> --map-group=<outer gid> -- env -i ...'` (util-linux 2.39 or later) and log the form used |
| O3 | Mac sandbox profile with localhost allowed | macOS only; to confirm on a dev fixture: M-L1 once under the profile; the loopback probe passes |
| O4 | E15 expected endpoint set under N-L1 and the Mac profile | **closed by reading the source (2026-12-12)**: the set is empty, and it can only be measured on Windows, so E15 is not run in A-L3 or M-L3 (section 4, rulings §188) |
| O5 | P-2 timeout: no stored field at 3190b5597 | **closed in writing (2026-12-09)**: record line and check in section 10.1. The run-notes files are named there; the operator log of R-1 to R-6 is named by the lead |
| O6 | P-9a rebuild of the diffs from P-8 outputs | **closed (2026-12-12)**: `ta_paid.py diffs`, section 6.1. Tested on made-up numbers only. The stored files do not exist yet; XC-13 must write them in the form of section 6.1 point 5 |
| O7 | `{LIST}`: the named input folders and the record layout | **closed (2026-12-12)**: the two list files of section 0.2 and the layout of section 10.1, checked against the stored folders. The songs are O9 and `{RPA}` is O11 |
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
  section 4, "Every line as run"). Files: `rp031/stage1/run-notes.md` and `rp031/stage2/run-notes.md`, and for R-1..R-6
  the operator log that the lead names. Their sha256 values go into the part log before P-2.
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
  fit), reported with "timeout not recorded" and never rerun. Known from the Linux step: the run notes of stage 1 and stage 2 hold no
  command line per call (8 and 63 folders), so those runs are reported as "timeout not recorded". For arm C of stage 1 only the released
  template with `P00n` is recorded. R1-B2B4 has two command lines for one result, because it ran in two segments. A
  missing flag matters: at 3190b5597 `bench` and `aisong` default to 300 s for Claude
  (real_validation.cpp:2319, :2887), and neither result.json nor the wire log stores the value.
- The check is done by hand and its outcome is written into the part log. `ta_paid.py` is not changed.

**O7. `{LIST}` and the record layout.**

The lists are no longer written by hand. `list-entries.txt` and `list-paid.txt` (section 0.2) were made from the folder
names in MidiGenesis-out at 2dcf0545b and hold 37 and 219 folders. All paths below are relative to MidiGenesis-out.

*Offline entries.*

| Entries | `{REC}/E-NN` | Notes |
|---|---|---|
| REC36 except E39 | `rc1/offline/Exx-r2/E-NN`, for example `rc1/offline/E07-r2/E-07` | files as in section 0.9 |
| E39 | `rc1/offline/E39-r3` | the files sit directly in the folder. `E39-r2` holds only sub-runs |
| E32 | `rc1/offline/E32-r2/E-32` | packed only as an input of `{E39ROOT}` |
| E15 | `rc1/offline/E15-r4/E-15` (last attempt; `E15-r3` before it) | no result.json, no manifest.json; not packed |
| E44 | `rc1/offline/E44-r2/E-44` | a not_run result; not packed |
| E26 | none | never run |
| Refused first attempts | `rc1/offline/Exx` of E03, E04, E08, E15, E17, E31, E32 and E52, and `E15-r2` | kept; no result values; not inputs |

Beside each `E-NN` folder stand bundle.zip, plan.json, run.log and the other run-all files; E51-r2 has no bundle. The
bundles of E03-r2 and E06-r2 are stored in git as numbered parts (`bundle.zip.part-00` and on, with
`bundle.zip.parts.sha256` and `bundle.zip.sha256`) because the whole file is too large for GitHub. Only H-3b reads a bundle.

*Songs* (`{RECSONGS}/E-NN`), for A-L3 and M-L3 only. The folder is the one that manifest.json `songs.folder` names, under
`C:/GIT/MidiGenesis/.claude/worktrees/rc1-exec2/`, which is in no git repository. That worktree stays until O9 is closed.

| Entry | Run stamp | Songs | In MidiGenesis-out at 2dcf0545b (`rc1/offline/exec2-experiments/E-NN/<stamp>/songs`) |
|---|---|---|---|
| E01 | 20261210T182115Z | 1350 | no |
| E02 | 20261210T163744Z | 600 | incomplete (345); not used |
| E03 | 20261210T141332Z | 4608 | yes |
| E04 | 20261211T142212Z | 0 | no; the folder holds only an index |
| E07 | 20261210T183528Z | 50 | no |
| E10 | 20261210T174111Z | 288 | no |
| E17 | 20261210T163023Z | 480 | yes |
| E29 | 20261212T084108Z | 3864 | no |
| E31 | 20261210T144304Z | 1296 | yes |
| E59 | 20261210T183005Z | 240 | no |
| E64 | 20261210T182704Z | 288 | no |
| E65 | 20261210T183610Z | 1369 | no |

That is 14,433 songs in 11 entries. E04's folder with 0 songs is not in the copy list of rulings §188; it must be added,
or A3-5 has no index to compare for E04. E32 also has an empty songs folder, but it is not run in A-L3.

*Paid folders* (list-paid.txt). Each paid run folder holds result.json, wire.jsonl, checkpoint.jsonl and, for most,
keep-copy.json; the A, B and D folders also hold cells.jsonl.

| Folders | Placeholder | Content |
|---|---|---|
| `rp031/stage1` | `{RP1}` | `02-ab`, `03-d`, `04-c-P001`..`P006` with `-work`, the dry, preflight and refused `connect` folders, `songs`, `run-notes.md`, `attempts.md` |
| `rp031/stage2` | `{RP2}` | `b2-ab`..`b5-ab`, `b2-d`..`b5-d`, `c-P007`..`c-P030`, `c2-P001`..`c2-P030` with `-work`, `var-a`, `songs`, three checkpoint files, `run-notes.md`, `attempts.md`, `room.log` |
| `rc1-supp/R1-B2B4` | `{R1}` | one run folder |
| `rc1-supp/R2-A-low`, `R2-A-high-n6`, `R2-A-high` | `{R2}` | one run folder each |
| `rc1-supp/R3-C3-P001`..`P030` with `-work` | `{R3}` | one per brief |
| `rc1-supp/R4-Clow-P001`..`P030`, `R4-Chigh-P001`..`P030` with `-work` | `{R4}` | one per brief |
| `rc1-supp/R5-D2`, `R5-D2-rank` | `{R5}` | the run folder; pool.json and rank.json per brief |
| `rc1-supp/R6-C4-P001`..`P015` with `-work` | `{R6}` | one per brief |
| `rc1-supp/songs` | songs of R-1 to R-6 | index.csv, `aisong`, `bench` |
| the XC-13 output folder | `{RPA}` | O11 |

Not in any list: `rc1-supp/R1-B2B4-seg1-copy`, the dry folders, `RR`, `RRX`, `keytest` and `runner`; E43 and E63; the
holdout and its backup; `{X38}` (deviation item 42); the MIDI lane and the reserve-build outputs (0.10).

*Records* (round level): results/ and evidence-release/ under `docs/lab/engineering/rounds/round6/` at 6486ee3b9 in the
MidiGenesis repository (T-1r). results/ holds result.json, manifest.json, deviations.md and result.md for each of the 38
entries with a result, and no raw.json.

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

- 2026-12-15, revision 5 (from the Linux legs of 2026-12-12 and the timing group of 2026-12-14/15; rulings §207, §213, §215 to §223, §229, §235, §237, §257):
  in `{E41ROOT}` the manifest field `driving_clean` is false by construction (three files changed on purpose) and is not a
  difference; for an integer count that differs in an arm that calls the program once per document (E49 bytes arm), the leg
  lists the per-call replies of both sides to name the first differing call before any label other than `unexplained`; the name `main` in I-S2;
  `{E41ROOT}`; the root check of section 1.1b for every part; saved checks and ledger hashes in 0.7; the paid inputs named in 0.8; allowed
  leftovers in I-S4; the effort per line in P-2; the exit codes of R5-D2; 240 cells in P-9a; `revision` in P-8; the rules for .mgl copies,
  E08 and the load record in section 4. Sections 0.2 and 7 are unchanged.
- 2026-12-12, revision 3, item 4 (rulings §185 and §188, `trackA-layout-and-mismatches.md`): status changed to "ready to
  freeze". Linux runs first (item 70). REC36 and RUN35 replace ALL40 and RUN38 outside A-L1, with labels for the rest; E32
  moved to "no result in the record". Corrected I-S2, I-S4, I-S5, I-L3, I-L4, H-1 to H-3b and T-1 to T-5, on every host.
  E43 and E63 left out of A-L1, with check A1-0c. `{E39ROOT}` on every host. E01's limits. New layout, songs and paid tables
  replace O7's table; two list files added to section 0.2. results/ and evidence-release/ come from 6486ee3b9.
  rp031-report-v2.md replaces rp031-report.md. The pinned-commit rule. New open items O9 to O12, and the leg each one
  blocks. Section 7 is unchanged.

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
