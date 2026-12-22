# Data model: MG-4146

No stored format changes. Values written:

| Version | kind | author | provider.profile | provider.model |
|---|---|---|---|---|
| AI candidate applied (panel, list) | approval | the person | `candidate.ai_verb` | the candidate's provider parameter as a label, or `unknown-model` |
| Candidate of any source naming a provider | approval | the person | `candidate.<source>` | that label |
| Create applied | approval | the person | `ai_verb.create` | the backend's label, or `unknown-model` |
| Offline variant / tool / autonomy without provider | approval | the person | none | none |

Reading an old approval (user, kind approval, no provider; reason ends `[candidate <id>]`), through the lookup:

| Kept candidate | Shown as |
|---|---|
| found, AI work | written by a model (its label, or "unknown model") |
| found, not AI work | the person's |
| not found, or the candidates cannot be read | author unknown ("?" in the roll; no export mark) |
