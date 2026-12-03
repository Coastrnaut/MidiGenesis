# MG-462 Offline fallback choice: research notes

Round 3 research note. New source S830, read live on 2026-12-01 as a read-only page fetch (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused without new entries: S310 (Amershi et al.,
Guidelines for Human-AI Interaction), S396 (NN/g error-message guidelines).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S830 | PAIR, People + AI Guidebook: Errors + Graceful Failure | Provide paths forward from failure; Return control to the user | When AI fails, offer a path forward and hand control back with what the person needs to know to continue. | One explicit offline continuation per failed work item, with what failed and what the choice does; never automatic. | Automatic offline fallback; offering another remote provider. | `offline_fallback_check.cpp` (labels, person-only choice); `test_offline_fallback_panel.cpp`. |
| S310 | Amershi et al., CHI 2019 (reused) | G9 support efficient correction; G17 provide global controls | People need to correct, dismiss and control AI behaviour. | "Continue offline" and "Not now" are equal, explicit controls; "Not now" writes nothing. | Modal dialog that forces a decision. | Panel test: Not now leaves events unchanged. |
| S396 | NN/g, Error-Message Guidelines (reused) | Explicit indication; human-readable language; constructive advice | Say what went wrong in plain words and what to do next. | Blocked offers state that the unknown request must be decided first and where. | Generic "cannot continue" text. | Check: blocked reason present and refusal code `orch.fallback.blocked`. |

Design notes: offers are derived from the workspace on each listing (failed, interrupted or uncertain remote tasks and
pending MG-493 pauses); the choice delegates to the MG-494 provider switch (MG-360 history) and the MG-493 pause
resolution, so unknown outcomes, stale versions and read-only workspaces are refused by their single authorities.

Limitations: automated checks with scripted fixtures; no real provider failure was produced and no person used the
panel. Continuing offline changes which engine runs the task next; nothing here claims anything about the musical
quality of the offline result.
