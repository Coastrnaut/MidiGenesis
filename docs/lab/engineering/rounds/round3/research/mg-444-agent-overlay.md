# MG-444 Agent overlay: research notes

Round 3 research note. One new source (S622) and one registered source (S310) inform MG-444; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S622 | Sherwin, NN/g: Progress Indicators Make a Slow System Less Insufferable (2014) | Wait-animation progress indicators; Conclusion | Item counts ("3 of 50") help users judge progress when step times vary; inaccurate estimates damage credibility. | Stored states and exact counts keep the overlay credible where an invented percentage would mislead. | Per-task percentage or remaining-time estimate (rejected: no measured basis). | `core.agent_overlay` no '%' in any text; exact counts |
| S310 | Amershi et al., Guidelines for Human-AI Interaction (CHI 2019) | Table 1 (make clear what the system did and why; efficient inspection) | Users need to see what the AI did and be able to inspect it efficiently. | Each cell names the real proposals and candidates that touch it; selecting it lists their ids. | A global list without placement (rejected: acceptance needs cells). | `core.agent_overlay` ids resolve; `test_agent_overlay_panel` selectCell |

Decisions without an external source:

- Differences are computed by stable track and note ids against the current main head (the same identities the
  workspace uses for locks and merges).
- Tasks record only their role, so their coverage is shown through proposals of the same role; others are listed as
  "scope not recorded" instead of guessed.

Limitations:

- Read model only; accepting or rejecting stays with the composer session and workbench panels.
- No user study; automated tests only.
