# MG-497 Candidate browser: research notes

Round 3 research note. One new source (S880) and one registered source (S812) inform MG-497; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S880 | Nielsen Norman Group, Filters vs. Facets: Definitions | Filters vs. Facets | Faceted navigation is a set of filters, one per aspect of the content, which also shows what can be narrowed by; it costs metadata and interaction effort. | Five facets (task, branch, section, provider, status) drawn from stored records, values limited to those present, combined by intersection. | Free-text search (rejected); status tabs only (rejected). | `core.candidate_browser` independent filter oracle |
| S812 | GitHub Docs, Reviewing proposed changes in a pull request | Reviewing changes | Reviewers see each proposal with its state before deciding. | Each candidate row states its decision status in words, from the durable decision records. | A separate status store (rejected: second authority). | `core.candidate_browser` status oracle |

Decisions without an external source:

- Candidates are enumerated from the append-only candidate events (not by walking sessions), so free-standing
  candidates and candidates of unreadable sessions are still listed.
- A recorded decision wins over a moved base; "stale" is only for undecided candidates.
- Section labels come from the base version's sections whose bars equal the task region; otherwise "bars a-b".

Limitations:

- Listing reads every candidate event (bounded by the store's event scan limit); 500 candidates were measured within
  the bound on the build host only.
- The panel is not docked in the studio shell yet. No human usability evidence; automation only.
