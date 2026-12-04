# Research: Evidence C20-R4 (Phase 0)

## D1 Cache and copy provenance

- Decision: all four PDFs present in `docs/pdf/` (repro-urbano-evalmir-jiis2013.pdf, repro-six-replication-tismir2018.pdf,
  repro-annotated-corpus-scidata2025.pdf, repro-gesturefollowing-cmj2012.pdf); sha256 recomputed. Author copies
  (UPF repository for Urbano; McGill repository for the CMJ paper) are lawful open access; the entry states the copy
  is an author version and its page numbers may differ from the journal.

## D2 Eligibility of non-test papers

- Decision: merge as indirect only with a concrete, checkable locator content: Urbano (specific practices and their
  effect on replicability), corpus paper (what the recorded history lets a user trace, and validation before commit),
  CMJ case (what reconstruction after the fact missed in the observed case). Advice alone is dropped under the
  worker-brief opinion-only rule.
- Rationale: R4 says trails *let* outsiders inspect; design descriptions support that only as indirect, and a survey
  without analysis is not evidence.

## D3 Directness

- Decision: Six et al. direct (replication tested on an MIR system); corpus paper indirect (scout said direct;
  relabel logged); Urbano and CMJ indirect. All `music_domain: true`.

## D4 Counterevidence for the note

- Decision: keep Raff Sec 3.2 (code release not significant; reproducer avoided code) and Pineau Sec 2.4 (author help);
  add Six et al.'s finding that the replication matched only in correlation, not values, as the limit on what trails
  achieve (inspectable, not guaranteed equal).

## D5 Note revision and baseline

- Decision: `argument_note_revision` 3; baseline from the matrix (3 counted, 1 direct); the ledger's 2-verified
  baseline is reported to the lead as stale.

- Design-file refresh (2026-12-03): plan.md Target Platform refreshed to match delivery: the research worktree C:/GIT/MidiGenesis/.claude/worktrees/research-paper (branch research/paper).
