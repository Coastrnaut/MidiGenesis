# Data model: MG-2213

## LockWarningItem
| Field | Meaning |
|---|---|
| kind | "section" \| "region" \| "track" |
| name | section label, region lock id, or track name |
| reason | region lock reason (empty otherwise) |
| firstBar, lastBar | 1-based bars of the locked range |
| tempo, metre, key | which of them change inside the range |
| fromBar | 1-based bar of the first change inside the range |

## LockWarning
| Field | Meaning |
|---|---|
| items | sections (song order), region locks (id order), tracks (track order) |
| text | "This change reaches locked material:\n- section \"Chorus\" (bars 9-16): its key would change from bar 9\n..." ; empty when no item |
| malformed | the stored region locks cannot be read (named as one line) |

## Studio
- `StudioDocument::LockWarningConfirm = std::function<bool(const QString& text)>`; true = change anyway.
- Cancel: `apply()` returns false with code `doc.lock_warning.cancelled`; comp, history, dirty and versions unchanged.
