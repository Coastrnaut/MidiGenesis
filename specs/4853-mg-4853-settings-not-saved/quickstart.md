# Quickstart: MG-4853

Build the test runners, then `ctest -R "settings_not_saved|mg_4318|mg_4379|provider_settings|studio_prefs|netpolicy|connect"`. Expected: all pass.
By hand: make the settings file read-only, choose Offline on the Models page, read the message, start again: the stored mode applies.
