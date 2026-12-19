# Contract: `mg_evidence library-export`

```
mg_evidence library-export (--song DIR)... | --songs PARENT --out LIB [--batch NAME] [--json]
```

- Exit 0: batch written; text `library-export: <name> completed N refused N interrupted N ambiguous N total N`.
- Exit 2 `evidence.usage.argument`: no song, both --song and --songs, a song given twice, a bad batch name.
- Exit 3 `evidence.io.*`: a write or rename fails (the partial folder is removed).
- Exit 7 `evidence.library.batch_exists`: LIB/NAME exists; nothing is touched.
- Exit 5 `evidence.library.copy_mismatch`: a copied file's sha256 differs (no batch committed).
- With --json the result is the batch report.
