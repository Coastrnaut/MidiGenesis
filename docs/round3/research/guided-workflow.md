# Research notes: MG-555 Guided workflow

Reused sources: S680 (Horvitz 1999, principles of mixed-initiative user interfaces) and S310 (Amershi et al. 2019,
guidelines for human-AI interaction). No new source was needed. The journey is scripted automation of the UI; its
numbers are not a usability result. Agent work in the journey is a scripted MOCK, never a model.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S680 Horvitz 1999 | Weigh the cost of acting without confirmation; keep the person able to direct and correct the system | In guided mode nothing reaches main without the person's approval, and a rejection leaves main untouched | Auto-apply valid candidates (that is the autonomous draft policy, MG-557) | `usability.guided_record` (main_only_when_authorized) |
| S310 Amershi et al. 2019 | Support efficient dismissal and correction; remember recent interactions | Rejections are one action; every decision survives a close and reopen and is read back from the database | Decisions kept only in memory | `usability.guided_record` (decisions_saved) |

## Limits

- No in-app executor runs guided tasks offline on this build, so the scripted MOCK agent advances tasks and stores
  candidates through the product's session and candidate services; the person's side uses the real Approvals tab.
