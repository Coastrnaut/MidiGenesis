# Quickstart: check MG-5308

Needs a build of the studio tests. No network, no key, no model.

```powershell
ctest --preset agent-ninja-release -R "mg_5308|journey_followups|safe_questions|mg_4704" -j 8
```

| Check | Expected |
|---|---|
| `backlog.mg_5308.*` | the cases of the table "How each requirement is shown" in [spec.md](spec.md) |
| `test_journey_followups` | as before: no new question with an unchanged main |

By hand: open a song folder with a session's draft in the studio. A second writer needs the folder's lock, so a change from outside is only possible through a program that the studio
itself lets in (an assistant connected to the open song), or in the test.
