# MG-456 Inline correction: research notes

Round 3 research note. One new source (S814) and one registered source (S811) inform MG-456; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S814 | W3C, PROV-DM: The PROV Data Model | 5.2.1 Derivation; 5.2.2 Revision | A derivation produces a new entity from an existing one; a revision is a derivation yielding a revised version of the original. | A correction is a new child entity revised from the parent, with an explicit link; the parent is never changed. | Update in place (rejected); unlinked copy (rejected). | `core.inline_correction` (parent byte-identical, lineage) |
| S811 | Ableton, Live 12 Reference Manual: MIDI Tools | 11.2 Transformation Tools | Transformations act on selected notes, else the time selection. | Offline corrections act on chosen notes, else every in-scope note of the instruction. | Whole tracks (rejected). | `core.inline_correction` native correction oracle |

Decisions without an external source:

- Two scope checks: the instruction on the parent's music, and the combined change against the base under the task's
  own scope; both use the shared MG-362 checker, so locks are enforced the same way everywhere.
- A correction equal to an existing candidate is refused (prevents a lineage cycle), except the same child of the same
  parent (idempotent repeat).
- Offline corrections only (transpose, velocity, remove, length); provider-produced corrections use the same entry point
  with their own provenance once routing is wired (not done here).

Limitations:

- A crash between storing the child and its lineage link leaves the child without the link (still a valid candidate).
- No real provider correction was produced; fixtures are scripted mocks and native corrections, labelled as such.
