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
- US7: "Not approved: the region locks stored in this song cannot be read, so no plan can keep them. Nothing was started or sent, and the plan is kept: open the song's lock list or go back to a version whose locks can be read."
