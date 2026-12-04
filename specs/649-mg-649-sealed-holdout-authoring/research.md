# Research: Sealed holdout authoring

## R1 Hash-file format

- Decision: `<sha256>  <relative path>` per file (sha256sum text format), sorted by path, then `set <sha256>`; set hash = sha256 of the file lines joined with LF.
- Rationale: readable by `sha256sum -c` style tools for the file lines; the set line binds the whole list so one value pins the set in later manifests (R6-004, R6-230 evidence-build record).
- Alternatives: JSON manifest (rejected: the section fixes the text format); Merkle tree (unnecessary for 72 files).

## R2 Schema dialect and validation without dependencies

- Decision: JSON Schema draft 2020-12, restricted to basic keywords; the seal helper validates sidecars with a small stdlib validator covering exactly those keywords.
- Rationale: no third-party packages in governance checks; `python -I` offline.
- Alternatives: `jsonschema` package (rejected: not guaranteed installed; network install forbidden).

## R3 Target representation

- Decision: each target is `{ "value": ..., "stated_in_text": bool }`; sections value is an ordered list of `{name, bars}`; length_bars equals the sum of section bars (checked by the seal helper).
- Rationale: one shape for all targets lets a scorer separate text-stated attributes from sidecar-only ones (the E63 phrasing-coverage use).
- Alternatives: parallel `stated` map (rejected: easy to drift from the values).

## R4 Repository-absence check

- Decision: list repository files via `scripts/repo_files.py` (git ls-files, tracked plus untracked non-ignored), hash those up to 1 MiB, compare with the 72 listed hashes; also refuse any path under `tests/fixtures/r6/holdout/` other than `sealed.sha256`.
- Rationale: catches a committed copy under any name; size cap keeps the run short.
- Alternatives: compare paths only (rejected: a renamed copy would pass).

## R5 Where the files live

- Decision: `{main}/out/r6-holdout/` (preamble P1), `{main}` from `git rev-parse --path-format=absolute --git-common-dir`.
- Rationale: outside every slot or worktree, survives slot resets; `out/` is gitignored.

## R6 Musical content

- Decision: briefs and songs are written for the project from general musical knowledge and the MGL documentation; no reference to existing songs or artists; genres described generically.
- Rationale: constitution VII and the hard rule against copied songs and artist imitation.
