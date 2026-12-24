# Data model: MG-4562

One new event kind: `reply_unsaved` in `events.log` (cell, attempt, state `stopped`, note = the file), written before the after-send usage read; today there is
no such event (the code is only in the cell's `end` event). The halt (`stopped`, `factory.reply_unsaved`, exit 5) of MG-3930 is set at the same moment. A
weekly, credit or login refusal of the same cell replaces the code when it is read (spec FR-005). The held cell's `record.json` is as MG-3930 (state `held`, `unsaved[]`).
