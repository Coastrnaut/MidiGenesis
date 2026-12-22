# Contract: receipt landing (MG-2448)

```cpp
namespace mg::ws {
enum class LandingState { Landed, ReceivedNotLanded, NotLandedUnchanged, NotLandedChanged };
std::string_view landingStateName(LandingState s);  // landed | received_not_landed | not_landed_unchanged | not_landed_changed
struct EditLanding { ...; std::string text() const; };
struct RestoredReceipt { std::size_t count; ... };
// Errors: ws.landing.not_found, ws.landing.base_mismatch, ws.landing.branch, ws.envelope.*, ws.store.*. Stores nothing.
Result<EditLanding> editLanding(WorkspaceService& song, const AttemptId& attempt, std::string_view branch);
// Errors: ws.landing.not_found, ws.landing.base_mismatch, ws.landing.original (Original hash differs), ws.envelope.*, ws.store.*.
Result<RestoredReceipt> restoreReceipt(WorkspaceService& song, const AttemptId& attempt);
}
```

Sentences (`EditLanding::text()`):
- landed: "The edit landed as version <rev> (its notes are in the song's history)."
- received_not_landed: "The result was received and stored; it has not been applied (it waits for your decision or was declined)."
- not_landed_unchanged: "The edit did not land; the song's notes are unchanged since version <base>."
- not_landed_changed: "The edit did not land; the song's notes changed since version <base> by other edits."
