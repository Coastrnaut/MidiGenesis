# Data model: The consent says where answers are stored (MG-4398)

No stored data changes.

| Thing | Before | After |
|---|---|---|
| Consent text | ends with "MidiGenesis never reads Claude Code's sign-in." | the same, then one space and the new sentence |
| `wording_sha256` of a new consent | fingerprint of the old text | fingerprint of the new text |
| Old consents | counted | do not count; the person is asked (MG-4374) |
| Answer files | in the data folder | unchanged |
