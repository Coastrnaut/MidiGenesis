# Contract: approval inbox edit and analysis (studio)

- Buttons: "Edit candidate (Alt+I)" enabled on a guided patch row; "Discard edit (Alt+Y)" enabled when the selected row is an undecided edit. Approve (Alt+A) and Reject (Alt+R) act on an edit like on any candidate.
- Edit opens a modal "Edit candidate" dialog with the layered roll editor on a copy of the candidate; Save stores via `storeEditedCandidate`; Cancel stores nothing. Escape cancels and returns focus to the inbox row.
- Every guided patch row's text gains one analysis line: "Analysis: N added, N removed, N changed; tracks ...; locks ok | locks refused: ...; measures ... | measures not available". Edited rows say "edited by you from <role>'s candidate". No state depends on colour.
- Accessible names: the buttons keep their visible text; the dialog's title is its accessible name.
- keyboard.md: an "Approval inbox" row for Alt+I and Alt+Y. gui.menu_letters_free stays green.
- Zero provider calls; refresh writes nothing.
