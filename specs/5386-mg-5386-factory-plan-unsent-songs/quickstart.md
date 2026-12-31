# Quickstart: MG-5386

Only with the stand-in program, the mock and planted routes; no real send.

1. Plan and approve three songs, send the first, stop. `factory plan --unsent-from` into a new folder: the plan holds songs 2-3.
2. Before the approval, the new folder sends nothing. After it, the old folder refuses run, rerun of song 2 and interleave, and the new folder sends songs 2 and 3. Three starts in all.
3. End the program before the note, between note and approval, and after the approval. After each, start the old folder and then the new one, and the other way round: no song is started twice.
4. Make the note unwritable and unreadable: no approval, no send.
5. Plans kept in the tests: the same check sums.

```text
ctest --preset agent-ninja-release -R "mg_5386|mg_5375|factory"
```

Planted faults. Each takes out one rule alone. Kept as patches in this folder and not built; building one needs the owner's yes.

| Patch | Rule | Test that turns red |
|---|---|---|
| `planted-approval-before-note.patch` | the note comes before the approval | `backlog.mg_5386.stops`, "ended before" |
| `planted-damaged-note-replaced.patch` | a note that can't be read is never replaced | `backlog.mg_5386.approval`, "a damaged note" |
| `planted-old-approval-kept.patch` | the old approval is withdrawn | `backlog.mg_5386.approval`, "the old approval is withdrawn" |
| `planted-plan-not-compared.patch` | the old plan's check sum is compared | `backlog.mg_5386.approval`, "another plan in the old place" |
| `planted-take-over-once.patch` | every approval runs the take-over again | `backlog.mg_5386.new_folder`, "approving again writes the note again" |
| `planted-old-folder-begins.patch` | old folder: the look before the run | `backlog.mg_5386.old_folder`, "the run doesn't even begin" |
| `planted-old-folder-books.patch` | old folder: the look before a booking | `backlog.mg_5386.old_folder`, "song 4 isn't even booked" |
| `planted-old-folder-last-look.patch` | old folder: the look right before the start | `backlog.mg_5386.old_folder`, "after song 3 was booked" |
| `planted-new-folder-begins.patch` | the new folder looks before its run | `backlog.mg_5386.new_folder`, "the run doesn't even begin" |
| `planted-new-folder-goes-on.patch` | the new folder looks before each further song | `backlog.mg_5386.new_folder`, "while song 3 runs" |
| `planted-interleave-begins.patch` | an interleave asks the new folder's look first | `backlog.mg_5386.new_folder`, "no song of any run is sent" |
| `planted-approval-old-name.patch` | the old folder's new approval has a name of its own | `backlog.mg_5386.approval`, "older programs don't read" |
| `planted-place-not-asked.patch` | the approval holds only in its place | `backlog.mg_5386.new_folder`, "moved after its approval" |
| `planted-old-gone-ignored.patch` | the old folder is where the approval says | `backlog.mg_5386.new_folder`, "isn't where the approval says" |
| `planted-note-always-written.patch` | only what changes is written | `backlog.mg_5386.approval`, "only what is missing is written" |
| `planted-songs-before-lock.patch` | the songs are looked at again with the lock held | `backlog.mg_5386.old_folder`, "with the lock held" |
| `planted-mock-takes-real.patch` | a mock plan takes nothing from a real one | `backlog.mg_5386.plan`, "a plan with mock answers" |

The single reading of the note (no second look before it is written) has no patch: no test switch lies between two readings. It shows in the code, where `takeOver` calls `takenOver` once.
The third fault of the first draft is `planted-last-attempt-only.patch` of MG-5375.
