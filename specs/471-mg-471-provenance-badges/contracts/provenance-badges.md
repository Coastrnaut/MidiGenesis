# Contract: provenance badges (MG-471)

Header `include/midigenesis/orchestration/provenance_badges.h` (mg_core).

| Function | Contract |
|---|---|
| `badgeForCandidate(detail)` | kind per precedence: any row named "replay:..." -> replay; any mock flag / kind "mock" -> mock; profile "offline" and no rows -> algorithmic; only "claude" rows -> Claude; only "local-compatible" rows -> Qwen when the label contains "qwen", else local model; otherwise unknown provider. Model/version from `splitModelVersion(detail.model or newest row model)`, never set for mock/replay/algorithmic |
| `badgeForRevisionAuthor(author)` | "user" -> person; "system" -> system; "agent:<role>" -> unknown provider with the role; else unknown provider |
| `splitModelVersion(label)` | trailing "-YYYYMMDD", "-YYYY-MM-DD", "@ver" or ":ver" -> (name, version); else (label, "") |
| `candidateBadge(service, recordHash)` | `proposalDetail` then `badgeForCandidate`; errors `cand.*`, `ws.*` |
| `ProvenanceBadge::text()` | "<symbol> <word> - ..." ; mock: "scripted test result, not a real model"; replay: "recorded answer replayed, not a new model call" |

`ProposalDetail::auditRecords` (MG-455): the rows behind `audit`, same order. `TaskLastResult::badge` (MG-468).
Widget `mg::gui::ProvenanceBadgeLabel`: `setBadge(const orch::ProvenanceBadge&)`, `badge()`.
