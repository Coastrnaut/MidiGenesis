# Data model: MG-5329

Nothing stored changes. `reproduce` reads from `generation_settings.json`:

| Field | Use |
|---|---|
| `engines` | engine name per track name; asked first for AI and mock names, then against the catalogue |
| `missingAssets` | names missing at the export; asked against the catalogue as well |
| `request` | must be there to make the song again |
| `deterministic` | asked last, only when nothing above gives a reason and no engine is listed as missing |
