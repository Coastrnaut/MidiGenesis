# Contract: Record of the run

`checkpointKeepingDraft(branch, reason, caller, session)`

| Case | Result |
|---|---|
| newest record of the branch has a text | the new record names the same text |
| newest record has none, or there is no record | the new record has none |
| the text is damaged | the record is written all the same; reading it later says what it says today |
| read-only song, or the caller is an agent | the errors of `checkpoint` (`ws.service.read_only`, `ws.service.not_permitted`) |
| unknown branch | the error of `checkpoint` |

Texts of Run controls when the window could not store the typed text at the press:

- added to the message of Pause and of "Save and close": "What you typed is not kept yet (<reason>). The studio tries again every <n> seconds."

It is added after the message of the action and never replaces it.
