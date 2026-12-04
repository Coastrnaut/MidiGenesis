# MG-455 Proposal detail: research notes

Round 3 research note. One new source (S813) and one registered source (S310) inform MG-455; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S813 | Turpin et al., Language Models Don't Always Say What They Think (NeurIPS 2023) | Abstract | Chain-of-thought explanations can be plausible yet misrepresent why a model answered; biasing features shape them unmentioned. | A stated summary must not be presented as reasoning; show it labelled, beside verifiable changes and provenance. | Present as reasoning (rejected); hide all model text (rejected). | `core.proposal_detail` (heading, disclaimer, no reasoning claims) |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G11 make clear why the system did what it did | Explanations help people judge AI output. | The "why" is answered by exact changes, region, measures and provenance, with the summary as supporting text. | Measures only (rejected: hides findings). | `core.proposal_detail` field oracle |

Decisions without an external source:

- Rationale records hold only validated summary and findings (structured output), one per candidate, stored separately
  from transcripts; nothing here reads transcripts or raw responses.
- Source labels: "scripted test result (mock), not a real model", "native algorithms (offline)", or the recorded
  provider profile and model label.
- Audit rows are found by the stored blobs of the result (record, patch, version content).

Limitations:

- The provider ingestion path does not yet record rationales automatically (seam noted in the plan).
- No real provider result was inspected; all fixtures are scripted mocks or native results, labelled as such.
