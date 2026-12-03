# Research notes: MG-557 Autonomous workflow

Reused sources: S681 (Parasuraman, Sheridan and Wickens 2000, types and levels of human interaction with automation;
bibliographic record only), S680 (Horvitz 1999, principles of mixed-initiative user interfaces) and S310 (Amershi et al.
2019, guidelines for human-AI interaction). No new source was needed (the levels-of-automation paper is already S681).
The journey is scripted automation of the UI; its numbers are not a usability result. Agent work in the journey is a
scripted MOCK and nothing is sent.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S681 Parasuraman et al. 2000 (bibliographic) | Names the question of which functions to automate and to what level | Drafting is automated within limits; limits, start, cancellation and promotion stay with the person | Automatic promotion of a valid draft | `usability.autonomous_record` |
| S680 Horvitz 1999 | Weigh the cost of acting without the person | Requests stop at the person's limit and at cancellation; main changes only by the person's promotion | Unlimited run until done | `usability.autonomous_record` |
| S310 Amershi et al. 2019 | Make clear what the system can do and how well; support efficient correction | The run's state, limit and stop are shown in the Run controls; cancellation is one confirmed action | Silent stop | journey steps and evidence |

## Limits

- No provider or offline executor runs autonomous tasks in the studio on this build; the MOCK agent uses the product's
  autonomy admission and request journal, so "requests" are journal intents only.
- The autonomous session's own Promote has no control in the shell; the person promotes with Edit > Merge from branch
  (gap owned by MG-369).
