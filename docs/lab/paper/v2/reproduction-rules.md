# Reproduction comparison rules (draft, research lead, 2026-12-06)

> **Superseded 2026-12-09 (research).** The owner set a new reproduction order on 2026-12-09: "ok first reporduce on windows, then on linux, then on macos". The plan of record is now `docs/lab/research-review-audit/rev13-reproduction-plan.md` (REV-13). The body below is kept unchanged as the earlier draft. Mapping of the old tracks:
>
> - Old Track A, independent second Windows host: its recompute leg (A1) is now step W, "same-host recomputation (Windows, same frozen binaries)": every reported RC1 number recomputed from the stored outputs with the frozen bin-root binaries (manifest `cddd8b152`), zero paid calls, exact equality. It is a repeatability check, never called independent (deviation item 40). The old Windows A2 and A3 legs are dropped. The independent-host role moves to the macOS step.
> - Old Track B, Linux same commit: retired. Linux is now Track A, "same host, same commit, alternate OS and toolchain (Linux under WSL2)", legs A-L1 (dev fixtures), A-L2 (recompute from stored outputs) and A-L3 (offline re-execution of the RC1 offline entries), under the REV-13 section 4 tolerances. Not independent (deviation item 38, `8d24fd057`).
> - Independent host: "A-ind (macOS arm64): independent host, cross-platform, same project team". It is the first independent-host leg, not an independent group. Unpatched `macos-appleclang-release` build, cross-architecture tolerances; a needed platform patch means "not reproduced (platform patch needed)" (deviation item 39, `cb74b0013`).
> - Order: W, then Linux Track A, then macOS A-ind. REV-13 section 4 applies sections 1, 2 and 2a of this file to Linux Track A. This note does not change Track C. No step has run, and no outcome exists. Commands: `docs/lab/research-review-audit/trackA-commands.md` (in preparation).

These rules belong to `reproduction-plan.md`. Amended 2026-12-06 for the owner direction to land Round 7 engineering before the freeze: Track B is now a same-commit comparison (the platform_patch cause is removed, since any patch invalidates the track), and Track C is the pre-freeze equivalence proof. Amended again on 2026-12-06, after the owner's "Yes, amend both" (the CLAUDE.md amendment e912ef9cf): statistics now come from the C++ evidence module, and the cause `library_unspecified` is added. Both changes were made before any Linux build exists. They are written before any reproduction build or run, and before any Round 6 run of record. Once the MG-769 evidence-build record exists, its commit and record path are added in one dated commit. After that, the rules change only through a dated row in `deviation-log.md`, and never after any reproduction output has been seen.

## 1. Units of comparison

| Artifact | Track A (independent Windows host) | Track B (Linux, same commit, no patches) | Track C (pre-freeze equivalence, old vs simplified code, dev inputs only) |
|---|---|---|---|
| Realised notes per song, seed, arm and track (`notes_sha256` / `identity_sha256`) | identical | identical | identical |
| Stored SMF files | byte-identical | reported only; a writer difference is a finding, not a failure, if the note hashes match | byte-identical |
| `raw.json` (E39 sources) | byte-identical | values within the metric tolerances below; units, rows and statuses identical | byte-identical |
| `result.json`: outcome category, primary estimate sign, units counted, not_estimable/not_run reasons | identical | identical | identical |
| `result.json`: numeric estimates, intervals, raw p | identical | within the tolerances below | identical |
| Manifest hashes of inputs (entry, fixtures, plans) | identical | identical | identical |

"Identical" means equal after canonical JSON serialisation (sorted keys, the run's own float formatting). Run-specific fields are excluded and listed by name in the comparison report: wall time, dates, host name, run ids, absolute paths.

## 2. Track B numeric tolerances

The only allowed source of difference is floating-point evaluation order and math-library rounding across compilers (MSVC vs GCC/Clang, MSVC STL vs libstdc++/libc++). Tolerances are absolute, per value:

| Value class | Tolerance | Reason |
|---|---|---|
| Integer counts, categorical labels, boolean flags, ids | 0 | no floating point involved |
| Ratios and shares in [0, 1] (most harmony, melody, rhythm, interval, form, seam, texture, voice, arrangement metrics) | 1e-9 | sums of a few thousand terms in a different order |
| Log- or exp-based values (entropy, information, tension and curve fits, longform energy fits) | 1e-7 | libm `log`/`exp`/`pow` may differ in the last ulp, and fits amplify that |
| Correlations and Spearman rho (E43, E44 matrices, E64) | 1e-9 | rank-based, so they are exact unless the inputs differ |
| Statistics computed from the stored values (Hodges-Lehmann, bootstrap intervals, exact tests): the C++ evidence module that replaces `stats.py` (owner, 2026-12-06, "Yes, amend both") | follows its inputs: if every input value is within tolerance, the statistic must be within 10x the largest input tolerance. Resampling draws must be identical on both platforms, so they come from the module's own specified generator (no standard-library distribution, whose output is implementation-defined) | the same source and seeds on both platforms |
| `audio.*` metrics and anything rendered through a synthesiser | not compared in Track B; reported as out of scope | different synthesiser builds and audio stacks; Round 6 primaries do not use them |

A value outside its tolerance, or any difference in notes, counts, categories or signs, is a **mismatch**.

### 2a. Math-library rounding in the statistics module (ruling 2026-12-07, after CI run 47843315940)

On the GitHub Windows runner, `erfc` from the C++ statistics base differed from Python's `math.erfc` by 1-2 ULP, while both agree bit for bit on the owner's machine. That pattern is consistent with rounding in a different Windows C runtime (ucrtbase).
- **Machine of record.** The runs of record use the C++ statistics module on the owner's Windows machine. Their values are the record. On that machine, bit-exact parity between the C++ module and the Python oracle stays the acceptance, with the machine's `ucrtbase.dll` and Python versions written into the parity log.
- **Every other machine** (the CI runner, Track A, Track B Linux): `erfc`, `exp`, `log` and `lgamma` results may differ by at most 4 ULP. Values computed from them (normal-approximation p values, `prob_positive`, the BCa bootstrap adjustment) may differ by at most 1e-12, relative. Every derived decision must be identical: outcome category, Holm rejections, and interval-against-margin verdicts. A decision that differs is a mismatch. When it comes from a value within these tolerances, its cause is `float_order`, and the threshold rule of the pre-run note of 2026-12-07 applies.
- **Engineering's fix: chore C42, confirmed by research on 2026-12-07.** The C++ module calls the C runtime's `std::erfc`, as CPython does. A C++ `erfc` that does not use the runtime could not equal CPython (MG-898 D1), so the rule is:
  - the pins record their `ucrtbase.dll` version;
  - on the pinned runtime, the C++ module and Python must equal the pins bit for bit;
  - on any other runtime, the C++ module must equal the live Python on the same machine bit for bit (this is the parity claim). It is compared with the pins at 4 ULP or less (relative 1e-12 for derived values), not at the absolute 1e-7 log/exp tolerance, which says nothing about very small `erfc` values. The check reports "CRT differs from pins: X vs Y".
- **Runs of record.** The machine of record runs on the runtime version the pins name. Certificate B records the machine's `ucrtbase.dll` version at the candidate commit and at each run of record. If a Windows update changes it during the evidence window, the run is not stopped: the change and both versions are disclosed, and the values are compared with the pins at the tolerance above.

## 3. Mismatch causes (closed list)

Each mismatch is reported with the first differing event or value and exactly one cause:

1. `float_order`: shown by recomputing the value from the stored inputs in higher precision. If that cannot be shown, the cause is `unexplained`.
2. `library_unspecified`: the difference traces to behaviour the C++ standard leaves unspecified, which the two standard libraries implement differently. Examples are the order of equal keys after `std::sort` and the iteration order of unordered containers. The report names the call and shows, on a scratch copy, that a total-order comparator or an ordered container removes the difference. The entry is reported as "not reproduced (library_unspecified)": a portability finding, kept apart from `unexplained`, never a pass.
3. `toolchain_version`: Track A used a near-match toolchain that the record does not name.
4. `input_drift`: an input hash differs, so the run did not use the frozen inputs. That run is invalid and is re-run once on the correct inputs.
5. `unexplained`.

An entry with any `unexplained` mismatch fails reproduction for that track. An entry with a `library_unspecified` mismatch (and no `unexplained` one) is reported as not reproduced on that platform, with the call named. An entry with only `float_order` mismatches within 10x tolerance passes, with a note. Tolerances, seeds, inputs and code are never changed to remove a mismatch after it has been seen.

## 4. Reporting

- One report per track: `docs/lab/paper/v2/reproduction-<track>.md`. Outputs and full diffs go to the private MidiGenesis-out repository; this repository keeps only their hashes.
- Per entry: reproduced / reproduced within tolerance / failed (with causes) / not reproduced (with reason, for example holdout custody or audio scope).
- The paper's reproducibility text uses only these labels, per track. Track B is "same commit, alternate OS and toolchain". Track C is "equivalence of the simplified experiment code on development inputs, before the freeze"; it is not a reproduction of any result. Neither is called an independent-host reproduction.
- The run of record is never overwritten or re-graded because of a reproduction outcome.

## Record pins (added 2026-12-09, after the MG-769 freeze and before any reproduction output)

- Freeze commit: `3190b5597e03c27e7654af6060f7b9c455e4675c`. Freeze record commit: `3b30d4a9b`. Bin-root:
  `out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/`.
- Release-folder identity: the sha256 and size manifest of all 46 files in `<bin-root>/release` at commit `cddd8b152`
  (`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, blob sha256 f3557d99...). The build is not
  byte-reproducible: the T017 rebuild matched every version field, but 7 of 8 binary hashes differed. These bytes are
  therefore the only exact identity of what ran.
- Environment: `freeze-env.json` (sha256 0e65b221...) and the Qt listing `qt-listing.txt` (sha256 3aa654f4...), as
  recorded at the freeze.
- The RC1 runs are exploratory (owner, 2026-12-09). The labels above are unchanged. A same-host recomputation is not
  Track A as defined here; using it needs a dated, owner-approved deviation before any reproduction output.
