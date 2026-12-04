# Data model: Argument node C18 (RP-135)

Reuses `specs/rp-002-argument-nodes/data-model.md` (Claim node, Edge, Adversarial check).

## Node C18 (file `docs/lab/paper/argument-nodes/C18.md`)
| Field | Content | Source |
|---|---|---|
| Claim (final) | 1-2 sentences, "encode and check", no perceived coherence | `lit/C18.json` revised_claim |
| Warrant | "C18, because R1 ...; R2 ...; R3 ...; R4 ... Together ..." | final reason texts and notes |
| Qualifiers | audio-only palette; playlist/audio order; corpus-to-output duplication; no album layer | reasons, gaps, preregistration |
| Strongest counterargument + response | red team RP-155: constraints raise similarity while screens catch only near-verbatim copies and agree poorly with listeners; no album plan has run; conceded (production imprint moved to qualifiers) | `lit/redteam-C18.json`, `lit/C18.json` counterargument, `counterarguments.md` § C18 |
| Experiments | no album-level run; RQ18 blocked; X6 within-piece motif result | `experiments.md` |
| Edges | depends on C01; supported by C03, C17; relates to C19 (reciprocated); relates to C16 (tempo) (dated note 2026-12-03, convergence T054: was "C16 sibling"; relabelled in the node by T052, reciprocating C16's "relates to C18 (tempo)"; argument-map.md row in the relates-to form). Dropped (round 4): depends on C15 and qualified by C13 (not reciprocated), C14; each edge's one-clause justification is in `trace.md` | reciprocating nodes C03.md, C16.md, C17.md; `argument-map.md` + claim texts |
| Check | recorded form "review-round6-C18 — revise, fixes applied; closed (adversarial-review.md, Round 2 (node checks))" (dated note 2026-12-03, convergence: was "pending (lead).") | umbrella contract |

Validation: 250 words target, 275 hard limit, counted as whitespace tokens of the whole node block including the
heading and the Check line (`wc -w`, as in `node_review.word_count` of review rounds 5-6; spec.md Clarifications);
superseded 2026-12-03 (T047) by the RP-002 rule: six field lines, bold labels included, heading, bullet markers and
Check excluded (spec FR-007, SC-003);
each statement traceable; no music-quality or perceived-coherence claim.

Refreshed 2026-12-03 to match the delivered node (`docs/lab/paper/argument-nodes/C18.md`, round 6: 275 words by
`wc -w`): word limit and edge list updated; the earlier edge list (C01, C15, C19 depends on; C13 qualified by; C14
conditional) is superseded.

## Trace record (`specs/rp-135-c18-argument/trace.md`)
`| sentence | source_type (matrix|counterargument|experiment|claim-text) | source_id |`; dropped edges listed with a
reason.
