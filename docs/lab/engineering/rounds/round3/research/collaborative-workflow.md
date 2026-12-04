# Research notes: MG-556 Collaborative workflow

Reused sources: S310 (Amershi et al. 2019, guidelines for human-AI interaction) and S680 (Horvitz 1999, principles of
mixed-initiative user interfaces). No new source was needed. The journey is scripted automation of the UI; its numbers
are not a usability result. Agent work in the journey is a scripted MOCK, never a model.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S680 Horvitz 1999 | Weigh the cost of autonomous action against the person's control; let the person direct the collaboration | Agents work only on an isolated draft inside milestones the person approves in order; main never changes without an explicit merge | Agents writing main inside approved milestones | `usability.collaborative_record` (main_protected) |
| S310 Amershi et al. 2019 | Make clear what the system can do; support correction; remember recent interactions | The person approves milestones one by one (partial approval) and finds the draft and its staged results unchanged after returning | Draft kept only for the running session | `usability.collaborative_record` (draft_persists) |

## Limits

- No in-app executor runs collaborative tasks offline on this build; the scripted MOCK agent advances tasks and stages
  candidates through the product's collaborative staging.
- The merge into main is not exercised: with milestones left unapproved it is refused, and no merge control for
  collaborative sessions is reachable in the shell on this build.
