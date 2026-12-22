# Data Model: MG-2662

No new product data. Test cases:

| Case | Route | Input | Expected |
|------|-------|-------|----------|
| range | CLI | transpose to pitch 128 | exit 5 `studio.validation.ops`, store state unchanged |
| range | studio | Move deltaPitch to 128 | `pianoroll.edit_out_of_range`, score and head unchanged |
| missing | CLI | remove 99999 | exit 5 `studio.validation.ops` naming 99999 |
| missing | studio | Delete {99999} | `pianoroll.note_missing` |
| locked | CLI | transpose a Bass note (Bass locked) | exit 7 `ws.service.locked` naming Bass |
| locked | studio | Move a Bass note | `pianoroll.track_locked` or bridge `ws.service.locked`; head unchanged |
| sibling remove | CLI | remove A (look-alike B) | diff == {A}; B unchanged |
| sibling modify | CLI | modify B velocity | diff == {B}; A unchanged |
| stale | CLI | old base | exit 7 `ws.service.stale`, nothing written |
