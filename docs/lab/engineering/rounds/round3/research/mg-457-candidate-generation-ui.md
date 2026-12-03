# MG-457 Candidate generation UI: research notes

Round 3 research note. New source S820 and reused sources S326, S327, S398 and S622 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md. S820 was read on 2026-12-01 as a read-only page
fetch. Claims are paraphrased.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S820 | The Qt Company, QSpinBox Class | Detailed Description | A spin box has a minimum and a maximum (setRange). Special value text can stand for a choice at the minimum. A prefix and suffix can show units. | Count, seed and each limit are bounded spin boxes using the core contract's ranges. "No limit" is the special value text for 0 tokens or 0 seconds. A live label shows every limit before the job and the actual use after it. | Free text validated on submit (rejected: the limits stay invisible until an error). Hidden defaults (rejected: the acceptance requires visible limits). | `test_variant_generation_panel` limits text and `keyboardAndNames`. |
| S327 | Louie et al. 2020, Novice-AI Music Co-Creation via AI-Steering Tools | Findings on steering and alternatives | Musicians wanted control over generation and used tools that produce and compare several options. | Generate up to 8 variants of one task with explicit seeds. List every variant, including refused and not-run ones, so the person picks among real alternatives. | Generate a single answer (rejected: offers no alternatives). | `core.variant_jobs` three offline variants. |
| S326 | Huang et al. 2020, AI Song Contest | Co-creation findings | Teams generated many candidates and curated them by hand. | Candidates are stored and stay proposals. Only a person approves one, through the existing approval paths. | Auto-apply the best-scoring variant (rejected: removes human control). | `core.variant_jobs` main head unchanged. |
| S398 / S622 | NN/g, Visibility of system status; Progress indicators | Status visibility guidance | Show the actual state of a running system. | The panel shows real variant counts and states (stored, refused, failed, not run, interrupted), with no estimated time or invented percentage. | Spinner only, or an estimated time (rejected: section 4 forbids invented progress). | `test_variant_generation_panel` status and row text. |

Limitations: these are automated offscreen checks, not user research. The provider-backed path was exercised only with
scripted mock generators; no real Claude or Qwen request was made. The panel is a standalone widget. It is not yet
placed in the Studio 2.0 shell; that placement belongs to the composer journey (MG-466).
