# Contract: start screen revise and helper drafts

Start screen
- Heading label `startNewHeading`: "New song from a brief", above the existing Compose with AI and Compose offline.
- Button `startRevise`: "&Revise this song"; disabled with tooltip/accessible description "Select a recent song to revise it." when no existing recent song is selected.
- reviseSelectedRecent(): open as openSelectedRecent; switch to the recorded draft (or main, with "The draft <name> no longer exists; opened main." when missing); enter Compose in revise mode; returns false with the reason shown on failure.

Compose page in revise mode
- Label `composeReviseTarget`: "Revising <song> (draft <name>)" or "(main line)".
- Create button text "Revise song"; button `composeNewInstead`: "New song instead".
- Revise song: the revise handler; "" = taken by the AI verbs panel (prepared, shown); else the reason shown and Open in Edit offered.

Helpers
- Each of `RegionInstructionPanel`, `AiVerbPanel`, `CandidateFlowPanel` shows "Draft: <name>" in its header (object name `<panel>DraftLabel`).
- Hosts recreate the panel on a branch change; prepared AI verb requests are dropped with "The draft changed; prepare again".

Checker (in the GUI tests): rejects a start screen with an existing recent song selected and no enabled `startRevise`; rejects a helper whose draft label or read branch differs from the document's active branch.
