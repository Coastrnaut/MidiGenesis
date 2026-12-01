# Research: MG-454 Approval inbox

Sources: S812 (new, GitHub Docs "Reviewing proposed changes in a pull request"), S310 (Amershi et al., registered).

## Decision: one review queue with per-item approve / reject and a recorded decision
- Rationale: S812 describes reviewing changed files and submitting Approve or Request changes as a recorded review,
  with authors unable to approve their own changes; MidiGenesis agents likewise can never approve.
- Alternatives: per-mode panels only (rejected: the person must look in several places).

## Decision: order by stage, then musical scope
- Rationale: the durable task DAG runs foundation before sections before arrangement; reviewing in that order matches
  dependencies, and bar order within a stage matches reading the song.
- Alternatives: newest first (rejected: breaks musical context).

## Decision: compare by exact note changes and stored measures
- Rationale: S310 G2/G11 (make clear what the system can do / why it behaved): show the actual differences; audio
  audition is a later feature (MG-497..).
