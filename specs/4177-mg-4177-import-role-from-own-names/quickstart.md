# Quickstart: MG-4177

Build (second shared round): `mg_core_tests` and the studio test runner; a new configure is needed for the new GUI test.

1. Core: `ctest -R "^core\.mg4177_import_roles$"`, expect `mg4177_import_roles_check: OK`. It writes a song with one
   track per role, each named after its role with a program that alone reads as another role, and reads it back:
   13 of 13 under `names_v2`; today's roles under `program_v1` and by default; channel 10 "lead" stays drums;
   "percussion" on channel 10 is percussion; foreign names give byte-identical songs in both readings; a mark beats the
   name; bass by register does not take a named track. Planted: the program-only reading and a `names_v2` default fail.
2. Studio window: `ctest -R "^test_mg4177_import_roles$"` (offscreen). File > Import MIDI of that file through the import
   command: every role as named; the status message ends with "Roles from track names: ..."; a file without role names
   gives today's message and roles. Tracks named Drums, percussion and kit off channel 10, on it, and both: the song is
   stored, the window closed, the workspace opened again, and notes, channels and roles are the same. Planted: a drum role
   off channel 10 is refused by the store; spec-handover/planted-4177-drum-role-any-channel.patch turns both tests red.
3. Neighbours: `ctest -R "^(core\.release_velocity_round_trip|core\.lanes.*|test_import_preview|test_import_damaged|test_import_estimate)$"`.
