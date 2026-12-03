# Research notes: MG-310 User mental model

Sources: S380, S384, S327, S310 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S384 Chan (NN/g), Mental models | Users predict a system from beliefs formed by other products; models resist change; fix mismatches with clearer labels | Reuse familiar words (song, version, draft); one-sentence explanations for new concepts (role, proposal, candidate) | Storage vocabulary as UI labels (attempt, branch head, revision token) | Glossary checker: every term has a definition of at most 40 words and a "Not" line for the common confusion |
| S380 Nielsen heuristics 2 and 4 | Use the users' language; same words for the same things | One label per concept; Avoid lists enforced across docs/lab/engineering/rounds/round3/ux | Free wording per panel (today: Variations vs alternatives, Jobs vs tasks, Approve vs accept) | Label scan of quoted labels and discovery paths |
| S327 Louie et al. CHI 2020 | Generative tools can overwhelm with output; multiple alternatives and scoped steering improved reported trust, control and ownership in a 21-person study | Distinguish candidate (kept result), proposal (offered for review, scoped to tracks and bars) and alternative (option to audition) | A single "AI result" word | Workflows 2 and 3 use the three words distinctly |
| S310 Amershi et al. CHI 2019 | 18 guidelines for human-AI interaction, practitioner-validated | Words for state must make clear what the AI did and what is accepted: draft vs accepted, uncertain vs failed | Hiding drafts until accepted | Workflow 4 (uncertain task) and 5 (draft branch) |

## Findings from today's studio

Today's labels mix synonyms: "Variations" and "Make variations" (alternatives), "Jobs" (tasks), "Approve" in two
panels (accept), "Composer session" and "Composer workbench" (session and proposal review), window-title " *" for
unsaved changes. The mapping table in glossary.md records each; verify against the MG-302 inventory when merged.

## Limits

No comprehension testing with people (owner decision: no participant study). The workflow check proves internal
consistency of the vocabulary only.
