# Research: Evidence C20-R1 (Phase 0)

No NEEDS CLARIFICATION remained after clarify; these decisions fix the method.

## D1 Cache state

- Decision: all six candidate PDFs are in `docs/pdf/` (repro-mirdata-ismir2019.pdf, repro-six-replication-tismir2018.pdf,
  repro-guix-rb-2501.15919.pdf, repro-reprobuilds-2104.06020.pdf, arxiv-2202.02326.pdf, trisovic2022.pdf); sha256 is
  recomputed at implement and compared with each `cache_sha256`.
- Rationale: standing lead decision (docs/pdf is the cache; out/paper-cache only a legacy fallback).
- Alternatives: re-download all (unneeded traffic).

## D2 Placement rule against the narrowed reason

- Decision: support = the locator shows pinned or controlled environments changing re-execution or rebuild outcomes;
  contrary = a measured failure that environment pinning does not address (data copies/loaders, library or GPU
  nondeterminism); off-reason = failures from undocumented details (R4) or setup (R2), excluded with a pointer.
- Rationale: R1's revised text already excludes data, path and nondeterminism failures; placing such works as support
  would contradict it. Precedent: Bouthillier et al. sits in `contrary` as scope-bounding.
- Alternatives: drop all scope-bounding works (loses honest concession evidence); merge mirdata as support (contradicts
  the text).

## D3 Directness

- Decision: C20 rule (reproducibility or documentation tested on research software or music-computing instruments).
  Guix and Reproducible Builds concern general software packages: indirect. Chen et al. (DL training code): indirect,
  as the scout proposed. mirdata (measured MIR loader effects): direct.
- Rationale: lead context for this run; round-2 labels of existing links are unchanged.

## D4 Twins and identity

- Decision: published DOI is the key; the arXiv version read (2501.15919, 2104.06020, 2202.02326) is named in
  `version`. Identity: Crossref for IEEE/ACM DOIs, DataCite for the Zenodo DOI, OpenAlex for all.
- Alternatives: arXiv keys (would split identity from the matrix convention).

## D5 Note revision

- Decision: `argument_note_revision` 2; the new note keeps "Trisovic, Pimentel, Samuel measured" as the support,
  adds the rebuild studies only as provisional reinforcement, and concedes nondeterminism (Chen et al.), data copies
  (mirdata) and seed/data variance (Bouthillier et al.), with the LLM caveat (Atil et al.) kept.

- Design-file refresh (2026-12-03): plan.md Target Platform refreshed to match delivery: the research worktree C:/GIT/MidiGenesis/.claude/worktrees/research-paper (branch research/paper).
