# Data model: MG-3836

- **Shared default**: one whole number, 1 to 7; version 2. Read when plan prompt options are made without a version. The test switch
  replaces it for as long as the switch lives and then puts the earlier value back.
- **Arm request**: first request = version 1, no reasoning setting; repair turn = version 2, reasoning `low`. No other field changes.
- Nothing is stored; no schema changes.
