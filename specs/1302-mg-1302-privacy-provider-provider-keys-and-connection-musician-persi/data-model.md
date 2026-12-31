# Data model: MG-1302

- **Session-only key**: one Claude key in the memory of one studio window. It belongs to the window's key store object; every
  read of the Claude key in that window gives it first. Nothing of it is written.
- **Record** `sessionkey`: a name in the record that MG-4379 keeps beside the settings (`<settings>.stored`, or
  `protectionStored` in the registry). Set before the key is kept; cleared when the person enters or confirms a key. A record
  that can't be read names everything, so it counts as set.
- **Key state** (new values): session only; not confirmed (a key is stored, the record is set, nothing is sent with it).
- **Connect result** (new fields): `offersSession` (only the key store failed and everything is as before) and `sessionOnly`.
- Settings keys and consent records are as for a stored key, without key text.
