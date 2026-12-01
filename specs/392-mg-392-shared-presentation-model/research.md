# Research: MG-392 Shared presentation model

Sources S670, S671 (docs/research/sources.json); note docs/round3/research/shared-presentation-model.md.

- Decision: a presentation model that holds view state (current workspace, level, which revision each view has read)
  and references the domain owner, rather than views reading the document ad hoc.
  Rationale: S670 (Fowler, Presentation Model) separates view state and behaviour from the view so it can be tested
  without widgets; the domain data stays in the domain model.
  Alternatives: each workspace observes the document directly (today; no way to prove they agree); a full immutable
  copy per publish (duplicates the song; memory cost on 100k-note songs).
- Decision: one command object per action identifier, invoked from every entry point.
  Rationale: S671 (Qt QAction) - one action shared by menus, toolbars and shortcuts keeps state consistent; the
  dispatcher extends this with revision, read-only and enabled checks that are testable without Qt.
  Alternatives: per-widget slots (current; duplicated checks).
- Decision: refusal order unknown -> disabled -> no_song -> read_only -> stale; stale check only when the caller
  passes the revision it saw. The MG-327 compare-and-commit path stays the authority during the commit.
- Decision: legacy mode publishes `legacy-<n>`, attached mode the `w1-<seq>-<hash>` token (MG-327), so both modes are
  covered by one rule.
