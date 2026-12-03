# MG-504 Preference feedback: research notes

Round 3 research note. One new source (S892) and two registered sources (S039, S310) inform MG-504; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S892 | Christiano et al., Deep reinforcement learning from human preferences (NeurIPS 2017) | Abstract | People can give useful feedback by choosing the better of two short segments, with little effort per judgement. | Choosing between two auditioned alternatives (or no preference) is a cheap, repeatable judgement. | Star ratings (rejected); per-candidate thumbs (rejected). | `core.preference_feedback` |
| S039 | Bradley & Terry 1952, paired comparisons | Model | Pairwise outcomes estimate relative strengths. | The existing local fit (MG-283) summarizes the active choices, labelled provisional below its sufficiency rule. | A raw win count only (kept as tallies alongside). | summary equals an independent fit |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G15 granular feedback; G17 global controls | Let people give fine-grained feedback and control what is used. | Choices per pair with reasons; a per-task reset with a clear statement of what stays. | Silent learning (rejected). | `test_preference_feedback_panel` reset confirmation |

Decisions without an external source:

- Choices compare candidates of one task only; the reason is one line of at most 500 bytes (shared text rule).
- Reset appends a marker record; candidates, versions, annotations and the music are untouched.
- Choices never enter a role context or payload; MG-505 includes reasons only when the person ticks them.

Limitations:

- Reset choices stay in the song's history, backups and exports; secure erasure is a follow-up.
- No model is trained; the summary is the person's stated preference among these candidates, not a quality measure.
