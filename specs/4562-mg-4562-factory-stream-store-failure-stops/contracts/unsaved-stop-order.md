# Contract: order of the unsaved stop (MG-4562)

For a reply with an unsaved file, in this order: (1) halt set and `reply_unsaved` event written; (2) after-send usage read; (3) record.json written; (4) the
printed line. No `start` event of another cell may come after (1). Exit code 5, code `factory.reply_unsaved`, as MG-3930.
