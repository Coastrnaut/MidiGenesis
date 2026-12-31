# Contract: a note belongs to bars

`include/midigenesis/core/owned_bars.h`, no Qt, header only.

```cpp
struct OwnedBars { Tick begin, end; bool beginIsLine, endIsLine; bool contains(const Note&) const; };
OwnedBars ownedBars(const Composition& song, Tick begin, Tick end);
void fitBesideKept(std::vector<Note>& fresh, const std::vector<Note>& kept, const OwnedBars& range);
```

Bar 2 starts at tick 1920, bar 3 at 3840; the song has more bars.

| note | bar 1 | bar 2 |
|---|---|---|
| 1918 to 2400 | no | yes |
| 1900 to 1921 | no | yes |
| 1899 to 2400 | yes | no |
| 1910 to 1920 | yes | no |
| 1920 to 2400 | no | yes |
| 3838 to 4000 | no | no |

Who names the rule: `ScopedProposal::earlyNotes`, `CandidateRecord::earlyNotes`, `ProposalContext::earlyNotes`, `DeclaredScope::earlyNotes`.
All are 0 (start tick) unless set. `proposeRegeneration`, `makeScopedProposal` and a model's verb answer set 1.

Every note belongs to exactly one bar. In the last bar the end is no line. An edge between bar lines goes by the start tick.

`fitBesideKept`, for notes of the same pitch: a new note that starts before a kept one ends where that one starts; a new early first note
that meets a kept note which ends at the line or before it starts on the line. Kept notes are never changed. Other overlaps are left to the caller.
