# Research: A consent counts only for the text the person saw (MG-4437)

## 1. The AI verbs with the Claude API (read on 2026-12-23, base 70a1bfa761)

- The question is built in the window (`askApiConsentBox`, `src/gui/api_verb_transport.cpp:43`). The yes is stored by the route with model, cost limit
  and key label (`src/ai/api_verb_route.cpp:149-172`), without a trace of the text.
- `git log -S` finds one version of the text, from MG-3655. So no stored yes belongs to another text today.
- **Decision**: the route builds the text, stores its SHA-256 as `wording_sha256` and compares it at each send. The field has the name that MG-4374 uses.
- **Alternatives considered**: a number raised by hand. That is the gap of section 2.

## 2. Provider consents

- A stored yes carries `text_version` only when it is above `kConsentTextVersion` (`src/workspace/consent_store.cpp:48`), and a yes without it is read
  as `kConsentTextVersion` (`consent_store.h`, `ConsentGrant`). When that constant is raised to 2, every old yes is read as 2 and counts.
- The import of very old settings passes no number either (`src/qt/consent.cpp`, `importLegacy`); it would store them as given for the newest text.
- **Decision**: a constant of its own for the first number, 1, used for reading, for leaving out the field and for the import. With today's numbers
  the stored bytes are the same.
- Four texts lead to a stored provider yes: the question in three forms (`ConsentDialog`) and the statement of the window **Connect Claude**
  (`ConnectClaudeDialog::consentStatement`), whose yes is stored with the same number as the question for the Claude API.
- **Decision**: a test holds the four full texts, each beside its number. When a text changes, it fails and names the constant to raise.
- **Alternatives considered**: a fingerprint in the store. Everybody would be asked once more although no text changed.

## 3. Earlier changes of provider texts (from the history of the files)

| Date | Text | Number raised |
|---|---|---|
| 2026-12-03 | Connect Claude: "or the model pinned in the settings" added (138f5402af) | no, numbers did not exist |
| 2026-12-12 | server on this computer: the whole plan for `studio critique s5a` named (a9febce896, completed the same day in 680a9015fc) | yes, to 2 |

- **Decision**: no number is raised now; the first row is reported to the lead.
