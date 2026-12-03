# MG-454 Approval inbox: research notes

Round 3 research note. One new source (S812) and one registered source (S310) inform MG-454; both are recorded in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S812 | GitHub Docs, Reviewing proposed changes in a pull request | Starting a review; Submitting your review | Review changed files in a diff, then submit Comment, Approve or Request changes; the review is recorded with its status; authors cannot approve their own changes. | One queue of AI proposals with exact differences and recorded person-only decisions gives the same control. | Per-mode lists (rejected: scattered); session-wide approval (rejected: hides changes). | `core.approval_inbox`; `test_approval_inbox_panel` |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G8 efficient dismissal; G9 efficient correction | Dismissing or correcting AI output should be cheap. | Approve and reject are one action each from the keyboard. | Modal confirmations per item (rejected). | `test_approval_inbox_panel` (Alt+A, Space on Reject) |

Decisions without an external source:

- Order by stage (plan, foundation, sections, arrangement, review, approval), then musical scope (whole song first, then
  first bar): the order in which the durable task graph depends on its parts.
- Decisions reuse the existing mode decisions (guided, collaborative, autonomous); the inbox stores nothing itself.
- Stale candidates stay listed and marked; approving them is refused by the existing compare-and-commit.
- Keyboard: explicit panel shortcuts (Alt+A, Alt+R, Alt+C, Alt+U) instead of mnemonics, avoiding the main menu access keys.

Limitations:

- Compare shows note-level differences and stored measures only; audio audition is MG-497..511.
- The panel is undocked; no screen-reader session was performed (automation only).
