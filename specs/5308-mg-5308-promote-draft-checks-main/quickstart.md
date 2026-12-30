# Quickstart: check MG-5308

Needs a build of the studio tests. No network, no key, no model.

```powershell
ctest --preset agent-ninja-release -R "mg_5308|journey_followups|safe_questions|mg_4704" -j 8
```

| Check | Expected |
|---|---|
| `backlog.mg_5308.*` | the cases of the table "How each requirement is shown" in [spec.md](spec.md) |
| `test_journey_followups` | as before: no new question with an unchanged main |

By hand: show the session's draft branch in the studio, change main meanwhile (for example approve a change for main in the Approvals tab), then press **Promote draft**.
