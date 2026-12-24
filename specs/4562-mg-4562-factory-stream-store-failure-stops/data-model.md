# Data model: MG-4562

No new data. The `reply_unsaved` event (events.jsonl) and the halt (`stopped`, `factory.reply_unsaved`, exit 5) of MG-3930 are written earlier: before the
after-send usage read. The held cell's `record.json` is as MG-3930 (state `held`, `unsaved[]`).
