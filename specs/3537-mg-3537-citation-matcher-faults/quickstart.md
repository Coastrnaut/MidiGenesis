# Quickstart: verify MG-3537 offline

Prerequisites: the scratch worktree `<scratch>/rpw` of research/paper 306462d32 (contains 10779d87b, 8f50caf6a,
9aa264845); Python 3. No network, no spend, no real key.

1. New tools: from `<scratch>/rpw/docs/lab/paper` run `python -I tools/reread_audit.py selftest`,
   `python -I tools/oa.py selftest` and `python -I tools/test_integrate_redteam.py`; all must pass.
2. Old tools: save `8f50caf6a^:.../reread_audit.py` and `10779d87b^:.../oa.py` to `<scratch>/pre3537/` as
   `rr_pre.py` and `oa_pre.py`; run the scratch runner `python -I <scratch>/pre3537_run.py <scratch>/pre3537
   <rpw>/docs/lab/paper/tools <rpw>/docs/lab/paper`, which runs the new file's planted calls through the old
   `request()` and the planted matcher lines through the old `match_lines`.
3. Planted field: set one `music_domain` to null in a scratch copy of `evidence/literature/C01.json`; run the new and
   the `9aa264845^` generator; compare exit codes; restore with `git checkout -- .`.
4. Counting: generate `evidence-register.json` and `claim-evidence-matrix.csv` with the `9aa264845^` and the new
   generator and `cmp`; run `reread_audit.py counts` and `cites C01..C20` (plain) with the old and the new matcher and
   `cmp`.
5. `git status --short` in `<scratch>/rpw` must be empty.

Expected: see SC-001..SC-004.

## Result

Run 2026-12-18 (about 06:30-07:20 EST) on the detached scratch worktree of research/paper 306462d32, which contains
10779d87b, 8f50caf6a and 9aa264845. All offline with `python -I`; no network, no spend, a made-up key only; the
scratch tree was restored after every run (`git status --short` empty).

Matcher (findings 1-2), old `match_lines` from `8f50caf6a^` against `reread_audit.py selftest` at 306462d32:

| Planted case | Wanted | Old | New |
|---|---|---|---|
| co-author in a citation | none | hit (fail) | none (pass) |
| co-author in another work's entry | none | hit (fail) | none (pass) |
| neighbour in a list of citations | none | hit (fail) | none (pass) |
| name alone | name | none (fail) | name (pass) |
| citation; citation over two lines; own entry; longer name; same surname and year (unclear) | as listed in the self-test | - | pass |

Search client (finding 8), the new file's planted calls through the old `request()` from `10779d87b^`, and
`oa.py selftest` at 306462d32:

| Planted call | Old | New |
|---|---|---|
| no key | sent (fail) | refused, nothing sent (pass) |
| right after a 429 | sent (fail) | refused (pass) |
| a refusal does not end the wait | sent (fail) | refused (pass) |
| page too large (200) | sent (fail) | refused (pass) |
| unreadable reply | JSON error, cost not booked (fail) | booked as unreadable (pass) |
| good reply; call after the wait | booked (pass) | booked (pass) |

The new self-test also passes its 13 spend-cap cases and "key never printed or logged".

Register fields (findings 4, 5a, 7), generator from `9aa264845^` against 306462d32:

- Planted null `music_domain` in a scratch copy of `C01.json`: old exit 0; new exit 1 with
  "integrate: a music_domain value is not true or false, see validation-report.md".
- Current inputs: the new validation report lists 111 link-field problems (all "read in an arXiv copy, but the
  version does not say so") and 35 shared-author pairs in 26 reasons; the old report has neither section.
- `test_integrate_redteam.py`: ok.

Counting (AC-2): `evidence-register.json` (501 links, 392 verified) and `claim-evidence-matrix.csv` byte-identical
between `9aa264845^` and 306462d32; `reread_audit.py counts` and plain `cites C01`..`C20` byte-identical between
`8f50caf6a^` and 306462d32. No counted link changed.

Left with research under RP-735 (not citation-matcher faults; reversible lead decision): each cached file's real
format in the manifest (finding 3); reference list against the register (5b); manuscript file:line statements by
tool (6); licence and origin notes (9).

`scripts/experiments/citations.py` is not changed and no hashing was added.

Recording: MG-3537 is recorded from a gate whose revision contains the three research/paper commits (lead
2026-12-18); it is not in the 09:00 record.

## On main (2026-12-30)

`test_integrate_redteam.py` stays on research/paper only. Its planted cases for findings 4, 5a and 7 are now in
`integrate.py selftest`. From docs/lab/paper: `python -I tools/integrate.py selftest`, `python -I tools/oa.py selftest` and
`python -I tools/reread_audit.py selftest`. `oa.py selftest` uses a made-up key file in a temporary folder and never opens
the owner's; before this change it read the owner's key file once, to look for it in the logs.
