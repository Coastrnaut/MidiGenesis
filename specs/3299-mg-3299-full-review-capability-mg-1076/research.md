# Research: MG-3299

- R1 (AC-2) No default key: Ctrl+Alt+Shift+arrows are the piano roll's time-range keys (src/gui/roll_resize_bar.cpp:126-128, MG-1560); menu access keys and MG-527 assignable keys give a keyboard way without a new conflict.
- R2 (AC-4) Pattern by same-colour order, not by id: keeps every colour and today's patterns for ids 0..47 in order; alternative "style by song index" would change colours of songs with gaps in their ids.
- R3 (AC-5) Overlap by raw order: a played legato is a raw end after the next raw start; the rule keeps that relation after both move. Alternative "never overlap" would remove the player's legato.
- R4 (AC-7) `failed` only when non-zero: keeps the MG-667 goldens; alternative "always print failed" would need re-captured goldens.
- R5 (AC-3) The CLI and the studio already share the vault targets (src/cli_ws/studio_host.cpp:9-10); the gap is the proof, not the store.
