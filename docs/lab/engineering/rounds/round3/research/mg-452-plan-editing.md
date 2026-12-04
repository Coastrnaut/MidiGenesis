# MG-452 Plan editing: research notes

Round 3 research note. One new source (S810) and two registered sources (S310, S680) inform MG-452; all are recorded
in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S810 | Laubheimer (NN/g), Preventing User Errors: Avoiding Conscious Mistakes | Preview Results; Warn Before Errors Are Made; Support Undo; Confirm Before Destructive Actions | Preview wide-scope actions before committing; warn during input; support undo; use confirmations sparingly. | Validating and previewing the exact task graph before start, with problems by field, prevents planning mistakes before any cost. | Start then reject (existing, costlier); confirmation only (rejected). | `core.plan_editing` preview oracle; `test_plan_editor_panel` |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G9 support efficient correction; G8 support efficient dismissal | People need to correct and dismiss AI-related actions cheaply. | Rejecting a plan or branching an alternative is one action and keeps history. | Mutable single draft (rejected). | `core.plan_editing` reject/alternative |
| S680 | Horvitz, Principles of Mixed-Initiative User Interfaces | Considering uncertainty about the user's goals; direct invocation and termination | Let the person refine goals before automated services act. | The person shapes the plan before agents act; start is explicit. | Automatic start after the brief (rejected). | `core.plan_editing` start refusals |

Decisions without an external source:

- Plans are append-only workspace records (brief blobs + events keyed by the workspace id), following the MG-380 and
  MG-363 storage pattern; no schema migration.
- The preview graph is derived from the MG-358 default song plan; disabled kinds pass their prerequisites on, so the
  remaining order equals the full plan's order restricted to the remaining tasks (tested).
- The duration is labelled an estimate from the plan, not a measurement of music.

Limitations:

- Start is two transactions (session, then the start record); if the second fails, the error names the session and
  the plan stays draft (no automatic retry).
- The MG-447 structured brief is not merged; the plan draft defines its own brief fields (divergence note in the plan).
- No user study; automated tests only.
