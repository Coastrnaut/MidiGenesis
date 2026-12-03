# MG-451 Plan card: research notes

Round 3 research note. Two new sources (S806, S807) and one registered source (S310) inform MG-451; all are recorded
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S806 | Rezwana and Maher, COFI framework (arXiv 2204.07666) | Abstract | Co-creation is shaped by turn-taking, contribution type and communication; systems need more user-AI communication. | Show the planned structure in plain words before anything is accepted. | Generate first, explain never. | `test_plan_card_panel` |
| S807 | Google PAIR, Explainability + Trust | Calibrating trust; optimizing for understanding; stakes | Set expectations, explain key parts in understandable terms, flag limitations. | Plain-language card, estimate label, stated source, exact advanced view. | MGL only; prose only. | `core.composer_plan_card` |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G1, G2 (make clear what the system can do and how well) | Make capabilities and limits clear before interaction. | The card says when a plan is a preview, accepted, or detached reference. | Unlabelled plan views. | `core.composer_plan_card` source lines |

Decisions without an external source:

- The advanced view is the existing canonical MGL formatter's output; equality with the plan is checked by re-parsing
  (structural equality and identical canonical JSON), so there is a single authority.
- The preview uses the existing offline lead composer (no provider) and is never stored by this feature.

Limitations:

- S806 was read at abstract level only. Durations are estimates from bars, meters and tempos. No listening or user
  evidence is claimed.
