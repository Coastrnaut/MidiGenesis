# Data model: MG-2530 part 1

- **ConsentGrant (provider)**: + `rights` (text, "" = none). Stored as JSON key `rights` only when non-empty. A new
  grant for the same provider, destination and model replaces the stored one whole.
- **ConsentRequest (studio window)**: + `importedOrigin` (text, "" = the person's own material; else the song's
  `source`, e.g. `smf-import`, `song-text-import`), + `rightsConfirmed` (yes/no). Neither is part of the consent key.
- **Rule**: own material - any grant covers it; imported material - only a grant whose `rights` equals
  `send-rights-v1`.
