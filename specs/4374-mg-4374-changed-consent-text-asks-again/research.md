# Research: A changed consent text asks again (MG-4374)

## 1. What is compared

- **Decision**: the stored fingerprint against the fingerprint of today's text, filled with the version and model as stored in the entry.
- **Rationale**: the text names the version as Claude Code wrote it. The older rule treats "1.2.3" and "1.2.3 (Claude Code)" as the same version. With
  the program's current spelling the same text would ask again without reason.
- **Alternatives considered**: a text number raised by hand (forgotten once, and an old yes covers a new text); the fingerprint of the unfilled
  text (every stored consent would ask again at once, although nothing changed).

## 2. Where the rule sits

- **Decision**: in the route, used by `hasConsent` and by the facts for the guard.
- **Rationale**: `hasConsent` is asked by the window and once more by the provider before the start. The guard reads the entry by itself, so it
  needs the same answer. An entry that does not count is given to the guard as "no consent", which it refuses with `consent.required`.
- **Alternatives considered**: a new field and code in the guard; not needed, the person can do the same thing in both cases.

## 3. The other stored consents (read on 2026-12-23, base e16ba99584)

| Stored consent | Where | Text compared? | Finding |
|---|---|---|---|
| Claude Code in the studio | `src/qt/cli_studio_route.cpp`, `cli-route.json` | no | repaired here |
| Tab **AI verbs** with the Claude API | `src/ai/api_verb_route.cpp:149-172`, `consent.json` | no; model, cost limit and key name only, no fingerprint stored | same gap, larger change: reported |
| Claude API, servers on other computers | `src/workspace/consent_store.cpp:297`, `consent-store.json` | a text number, compared; raised by hand | works only if whoever changes the text also raises the number; no check watches this: reported |
| Server on this computer | the same store, number 2 (MG-1196) | as above | as above |
| Right to send an imported song | `src/ai/consent/send_rights.cpp:22` | asked for each send; the statement's name is compared | no gap |
| Song grants for test and replay answers | `src/workspace/consent_store.cpp` | no text; no real provider | no gap |
| Offer to use AI at the start | setting `ai/onlineOffer/choice` | only preselects; the person is asked in each session | no gap |
| Approval of a song batch | `src/ai/factory/factory_run.cpp:510-529`, `consent.json` in the run folder | bound to the plan's sha256, not to the text of the window | wanted: MG-4397 keeps approved plans valid |

- **Decision**: only the first row is repaired here.
- **Rationale**: the second row stores nothing to compare and its text is made in the window, with the amounts of one request in it. It needs a
  fixed part of the text, a new stored field and one more question for every person who said yes. That is a feature with its own id.
