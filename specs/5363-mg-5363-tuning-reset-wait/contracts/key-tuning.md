# Contract: when a note is tuned by key

A note without a channel for its bend is tuned by key only if, on its key and from its start until the tuning is restored:

1. no note of another part sounds, a note that starts or ends exactly at a limit included; a drum part (channel 10) isn't looked at, as before;
2. no note of the same part with a tuning of its own sounds.

The rules for the channel (its bend doesn't change during the note) and for the range of keys stay as in MG-3916.

A refused note keeps the bend of its part's channel and is counted in the part's `tuning_gap` / `dropped` item, with today's words
"<n> notes kept on the channel's bend". This contract narrows point 1 of amendment 001 of MG-3916.
