# Messages: MG-4362

- US2, `role_answer` in list and show: `used`, `not used: <why>`, `did not speak: <why>`, `not known`. In a dry run `why_not` is "dry run: nothing was asked".
- US3, Models panel (status line "API key status"), with words the program already has: "The key could not be removed: <reason>" and, when the key can still be
  read, the state line after it: ". API key stored in <store>". When the store reports success but the key is still there, the reason is "the stored key is still
  present after the delete".
- US3, AI settings page and local connection: MG-4823's `contracts/texts.md` and MG-4824.
- US5: struck, no message.
- US6, proven: "the request differs from record N only in its output limit (4096 recorded, 2048 now) (request hash mismatch, fingerprint version V; prompt, text, model
  and tools match); replay stopped". Several: joined with ", " and " and ". With a changed tool result: "... and in a tool call or tool result".
  Names: "output limit (A recorded, B now)", "reasoning setting (A recorded, B now)" ("none" when not set), "grammar (none recorded, one now)", "cache mark (set recorded, not
  set now)".
- US6, not proven: "the request differs from record N in its prompt, text, model or offered tools, or in a setting (output limit, reasoning setting, grammar or cache mark)
  (request hash mismatch, fingerprint version V)", and for the first record, when the run holds another output limit: "; it differs in its output limit (4096 recorded, 2048 now)".
- US7, only when the region locks can't be read; WHY = "the region locks of this song cannot be read, so nobody can tell what is protected", OUT = "Remove them in the Region
  locks panel, or go back to a version whose locks can be read":
  1. Question not asked: "Not asked: the song's region locks can't be read, so nobody can tell what is protected. Nothing was sent. Remove those locks in the Region locks
     panel, or go back to a version whose locks can be read, then ask again."
  2. Approval: "Not approved: WHY. Nothing was started or sent, and the plan is kept. OUT, then approve again."
  3. Start from a brief or a plan: "Not started: WHY. Nothing was sent. OUT, then start again."; resuming: "Not resumed: WHY. Nothing was sent. OUT, then start again."
  4. Repair not asked for: "The model's plan was not valid, and it was not asked again: WHY. OUT, then ask again." and what was kept, as before.
  5. Rest of a plan not asked for: "The model's plan was not complete, and the rest was not asked for: WHY. OUT, then ask again."
     The window doesn't ask for the rest of a cut plan today (`setContinuation` is off), so nobody can meet this text yet and no test shows it.
  With a lock that can be read, all five stay as MG-4740 has them.
