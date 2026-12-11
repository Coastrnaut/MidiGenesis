# Manuscript proposals for 10A.4-4 (X2 registration) and 10A.4-6 (hash scope)

Research lead, 2026-12-09. Rows 10A.4-4 and 10A.4-6 of `rev-status-2026-12-09.md` (do-now items 3 and 4).

The technical report now carries the detail:
- Section 6.2, "Registration note (X2; 10A.4-4)": the directional question against the two-sided family rule, and
  the metre arm wording, with the analysis form used.
- Section 11, "Hash scope (10A.4-6)" and Table T12: the Git blob id, the source-register PDF sha256, the archive index
  sha256 and the bin-root manifest commit `cddd8b152` (46 files), each with file:line.

`manuscript.md` is not edited here. Line numbers are those of `docs/lab/paper/manuscript.md` at research/paper
`f852632a8` (last change to the file: `084b19890`). Each proposal replaces one whole line.

## P1. Section 5.2, X2 (10A.4-4)

Line 538.

Old:

```
p = 7.6e-6). X2 shows nothing about free-form prose or LLM-written plans.
```

New:

```
p = 7.6e-6). X2 shows nothing about free-form prose or LLM-written plans. The registration asks a directional question (structured > prose) but sets two-sided family tests, and its arm text scores metre in the prose arm only while its secondaries also compare metre across arms on seed 1. The analysis used two-sided tests and both metre readings; with no non-zero difference, no reported number depends on either choice (technical report Section 6.2, registration note; not a deviation).
```

Basis: `paper/preregistration.json:10,23-28`; `paper/exp/stats.py:30-63`; `paper/exp/x12_analyze.py:53-73`;
`paper/exp/x12_run.py:57`.

## P2. Reproducibility statement, pointer to Table T12 (10A.4-6)

Line 1256.

Old:

```
same-machine repeatability. Technical report Section 11 gives the continuous-integration hash agreement, the fixture line-ending hashes, the artifact gaps and the licence classes.
```

New:

```
same-machine repeatability. Technical report Section 11 gives the continuous-integration hash agreement, the fixture line-ending hashes, the artifact gaps and the licence classes. Its Table T12 says which object each hash in this report covers: a Git blob id, a source-register PDF sha256, an archive index sha256, or the bin-root manifest (`cddd8b152` is a commit id; the manifest it adds lists the sha256 of all 46 frozen release files). A match between two recorded hashes is not a check of the bytes.
```

Basis: technical report Section 11, Table T12;
`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt:1-47`;
`research-review-audit/rev01-archive-reconciliation.md:18`.

## Note found on the way (no edit proposed)

Two notes put the word "blob" next to `f3557d99...`: `research-review-audit/rev13-reproduction-plan.md:90` and
`paper/v2/reproduction-rules.md:75`. That value is the sha256 of the manifest's committed (LF) bytes. The Git blob id
is `874881e3`. In a Windows checkout with `core.autocrlf` true the working copy has CRLF endings and hashes to
`5392a54b...`, so a check of the working file against `f3557d99...` fails until the line endings are normalised.
`v2/reproduction-rules.md` is a registered file and is not edited; Table T12 records the scope instead. The wording in
rev13 can be fixed in a later REV-13 pass if wanted.
