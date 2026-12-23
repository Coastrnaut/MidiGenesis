# Data model: MG-4110

- Stored network mode: present or absent in the settings file (`network/mode`). Absent = unchosen. A present but damaged value
  counts as stored (today's rule).
- ModelManager::modeStored_: true once the file holds a mode or the person picks one; never goes back to false.
- CliSendPreview::networkModeChosen (bool, default true): false while the route's check says no mode is stored.
