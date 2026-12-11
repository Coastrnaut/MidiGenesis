# Manuscript: planned reproduction order (W, Linux, macOS)

Owner decision: "ok first reporduce on windows, then on linux, then on macos". Step W approved 20:34 EST
(deviation item 40, pending the lead's append); Linux Track A is deviation item 38; macOS A-ind is item 39.
Planned-step wording only: no outcome is stated or predicted; Section 9 item 11 still says no independent-group
reproduction exists; the macOS leg reduces the single-machine limit only once run.

- File: docs/lab/paper/manuscript.md (CRLF kept, edited with Python newline='')
- Base: research/paper HEAD d6f21f425
- sha256 before: 44b94fe2a45d0e5a91a5b3b49b180869da13726c79873b75dc780cd3ff37dd94
- sha256 after: a47736f8329a19639b91b3a2c8a0a520e1f7e6e9f710a15279c5180ced4fd5f1
- Checks after: one `## 5. Results`; 0 `r6:`; 0 HTML comments; 0 `[@key]`; identifiers 158 (73 DOI, 85 arXiv) by the
  citations.py DOI/arXiv regexes, unchanged; every new or rewrapped line at most 120 columns (the one untouched
  over-long line before the new reproducibility paragraph is unchanged).
- Verb labels: planned steps are worded as untested hypothesis or plan ("would test", "has not run",
  "planned"); no result verb is used for any step.

## 1. Thesis paragraph (repeatability, not reproduction)

Old:

```
repeatability in ACM's terms, not reproduction by others): all 183 plans that an earlier build had accepted from Claude and Qwen (of 229
```

New:

```
repeatability in ACM's terms, not reproduction by others; the planned Windows, Linux and macOS steps, none run, are
listed in the reproducibility statement): all 183 plans that an earlier build had accepted from Claude and Qwen (of 229
```

## 2. Section 5.8 plan-and-run paragraph (same-team repetition)

Old:

```
that session; the research ledger records its outcome, not its runs).
```

New:

```
that session; the research ledger records its outcome, not its runs). The planned step W (reproducibility statement;
deviation item 40 (pending)) is likewise a same-host repeatability check, not an independent reproduction.
```

## 3. Section 7.2 RC1 SLOT I (re-execution step)

Old:

```
what RC1 adds, written only after slots C-H are filled.]**
```

New:

```
what RC1 adds, written only after slots C-H are filled. The re-execution sentence names which planned steps (W, Linux
Track A, macOS A-ind; reproducibility statement) have run and states no result for a step that has not.]**
```

## 4. Section 7.3 Re-execution (C20) falsifier (second machine with the same binary)

Old:

```
following the pinned build instructions could not build or run it.
```

New:

```
following the pinned build instructions could not build or run it. None of the planned steps in the reproducibility
statement has run, and none is this same-binary test: step W and Linux Track A use the same host, and the macOS
A-ind leg uses its own unpatched build with cross-architecture tolerances.
```

## 5. Section 9 items 10 and 11 (determinism beyond one machine; independent reproduction)

Old:

```
    reproducible: hosted API outputs often differ at temperature 0, and local Qwen repeatability is untested.
11. Independent reproduction. Same-team reruns are repetitions, not reproduction.
```

New:

```
    reproducible: hosted API outputs often differ at temperature 0, and local Qwen repeatability is untested. The
    planned macOS A-ind leg (deviation item 39) would test the single-machine part only once run; it has not run.
11. Independent reproduction. Same-team reruns are repetitions, not reproduction. No independent-group reproduction
    exists: every planned step (W, Linux Track A, macOS A-ind) is run by the same team, and A-ind is an independent
    host, not an independent group.
```

## 6. Reproducibility statement and artifact availability (new paragraph)

Old:

```
same-machine repeatability. Technical report Section 11 gives the continuous-integration hash agreement, the fixture line-ending hashes, the artifact gaps and the licence classes.
```

New:

```
same-machine repeatability. Technical report Section 11 gives the continuous-integration hash agreement, the fixture line-ending hashes, the artifact gaps and the licence classes.

**Planned reproduction order.** The owner fixed the order Windows, then Linux, then macOS. None of the three steps has
run, and this report states or predicts no outcome for any of them. Step W is a same-host recomputation (Windows,
same frozen binaries; deviation item 40 (pending)): it recomputes every reported RC1 number from the stored outputs
with the frozen bin-root binaries, at zero paid cost, and requires exact equality; it is a repeatability check, not
an independent one. Linux Track A (deviation item 38) runs on the same host, same commit, alternate OS and toolchain
(Linux under WSL2), in three legs (dev fixtures, recomputation from the stored outputs, offline re-execution of the
RC1 offline entries) under frozen tolerances; it is not independent. macOS A-ind (deviation item 39) is an independent
host, cross-platform, same project team: the first independent-host leg, not an independent group. It uses an
unpatched build; a build that needs a platform patch is reported as "not reproduced (platform patch needed)", and its
cross-architecture tolerances are fixed before any output is produced. Only the macOS leg, once run, bears on the
single-machine limit (Section 9, item 10); none of the three is an independent-group reproduction (item 11).
```

Lead follow-up 2026-12-09: deviation item 40 is on main at eaaf3d76d, so every "item 40 (pending)" now reads "item 40". Final sha256: 80c679d1c6391cc8b75032cd8d2a1457f3b2ad1dac504a480bacc360577c545b
