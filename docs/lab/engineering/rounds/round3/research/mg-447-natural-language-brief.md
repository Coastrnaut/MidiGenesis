# MG-447 Natural-language brief: research notes

Round 3 research note. One new source (S800) and two registered sources (S327, S641) inform MG-447; all are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S800 | Anthropic, Prompting best practices (Claude Platform documentation) | General techniques: Structure prompts with XML tags | Prompts mixing instructions, context and variable inputs are read more reliably when each kind of content sits in its own named section. | The musician's free text and the structured musical fields are stored as separate fields of one versioned record, so later payload builders can label each part and explicit fields can override the text. | One free-text box; concatenating fields into the prompt. | `core.composer_brief` round trip and conversion oracle |
| S327 | Louie et al., CHI 2020, Novice-AI Music Co-Creation via AI-Steering Tools | Findings on steering tools | Steering controls next to generation gave novices more sense of control and ownership. | Structured fields (genre, mood, tempo, meter, duration, instruments, constraints) sit next to the text box as steering controls. | Text only. | `test_brief_panel` field round trip |
| S641 | Microsoft 365 support, What is AutoSave? | AutoSave overview | Changes are saved automatically while the person works. | Edits mark the brief draft dirty and the periodic checkpoint keeps them; the explicit start action saves at once. | Save only on start (loses typing after a crash). | `core.composer_brief` scheduler edits; `test_brief_panel` reattach |

Decisions without an external source:

- Save-before-dispatch is enforced by a ticket that can only be produced after the store reports success and the
  re-read stored draft equals the brief (autocreator.md section 5, commit protocol item 1).
- Prompts that ask to imitate an artist or a work are saved as typed and refused at start (MG-249 detector).

Limitations:

- S800 is vendor guidance about prompt structure for one provider, not evidence about musicians. No listening, user or
  provider evidence is claimed; this feature contacts no provider.
