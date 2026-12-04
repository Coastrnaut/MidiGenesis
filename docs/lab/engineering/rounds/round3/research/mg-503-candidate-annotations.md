# MG-503 Candidate annotations: research notes

Round 3 research note. One new source (S891) and two registered sources (S310, S814) inform MG-503; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S891 | W3C, Web Annotation Data Model | 3.2 Bodies and Targets; 3.3.1 creator; 3.3.5 Motivation | An annotation relates bodies to targets without changing the target, names its creator and records why it was made (commenting, bookmarking, tagging). | A note, a favourite and tags are one person-made record about a candidate; the candidate and its music never change. | Notes inside the candidate record (rejected: changes hashes); a loose file (rejected: not durable). | `core.candidate_annotations`, `test_candidate_feedback_sqlite` |
| S814 | W3C, PROV-DM | 5.2 Derivation, Revision | New entities record where they came from. | Every save is a new numbered version; the latest wins. | Overwrite in place (rejected: no trace). | `core.candidate_annotations` history |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G12 remember recent interactions; G17 global controls | Keep the person's context and give clear controls. | Annotations persist across sessions; clear states its consequences. | Session-only notes (rejected). | `test_candidate_annotation_panel` |

Decisions without an external source:

- Tags are normalized (trim, lower case, unique, sorted; letters, digits, space, '-' and '_'), at most 16 of 32 characters.
- Notes share one text rule with MG-504/505 (`validatePersonText`): size, no control characters except line breaks, no
  key-shaped text.
- Annotations are never part of a role context or provider payload; MG-505 includes a note only when the person ticks it.

Limitations:

- Clearing keeps earlier versions in the song's history, backups and exports; secure erasure is a follow-up.
- Fixtures are scripted mock candidates; no provider is involved.
