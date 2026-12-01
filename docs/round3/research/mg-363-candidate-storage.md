# MG-363 Candidate storage: research notes

Round 3 research note. Source S372 (registered for MG-321) is reused and now also informs MG-363; S630 and
S631 (MG-362) and the MG-320/MG-329 decisions are reused. S372 was re-read live on 2026-11-30 as a read-only page fetch;
claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S372 | Pro Git, 10.2 Git Objects | Git Objects; Tree Objects; Commit Objects; Object Storage | Objects are stored under the hash of their typed content; changes create new objects; commits and trees name other objects and parents by hash. | Content-addressed candidate record and patch that name the candidate version and base revision by hash are verifiable, immutable and findable without transcripts. | Mutable table row (deferred: migration owned elsewhere); raw response only (rejected). | `test_candidate_store` corruptionIsDetected, availableAfterReopenWithoutTranscripts; `test_candidate_store_sqlite`. |

Design notes:

- The candidate score itself is the MG-329 draft version (agent author, own branch, never main); approval is the
  person's compare-and-commit with the record's base token and hash equality.
- autocreator.md section 5 requires the musical result to be stored and the raw response to be optional; the record
  never references a transcript or raw response, and MG-491 transcripts stay off by default.
- The evaluation stores counts, footprint and the 39 baseline symbolic metrics of base and candidate; unknown values
  are null. These are symbolic measures, not a quality judgement.

Limitations: the draft version and the record are written in two transactions (the shared MG-329 storage commits the
version itself); a crash between them leaves an unlinked draft version that is never reported as a saved candidate
and is linked when storing is repeated. A candidates-table mirror can be added when the store port exposes it.
