# Research: MG-1301

## R1. Where several loaded models get lost
- Decision: add `offersFor`/`offerById` beside `chooseOffer` and fill `LocalDetectResult::offers` from the models of the
  port that produced the first loaded offer.
- Rationale: `detectLocalModels` (src/qt/local_detect.cpp:385) returns at the first port with a loaded chat model, so
  that port's whole list is already in `r.models`; only the offer list is missing. `chooseOffer` stays the first offer.
- Alternatives: change `chooseOffer` to return a vector (breaks every caller and `test_local_detect`); ask later ports
  too (extra loopback requests the person did not need).

## R2. Ring or saved key first
- Decision: ring active usable key first, saved key second, none third; announced once per connection.
- Rationale: the ring carries per-key caps and the announced rollover (MG-871); a person who set up a ring expects it
  to be used. Missing ledger = old route keeps every existing install unchanged.
- Alternatives: saved key first (ring would be silently unused when both exist); ask each time (a prompt per connect).

## R3. One ledger location
- Decision: a Qt-free `keyRingLedgerLocation(EnvLookup, Platform)` giving the same folder Qt's AppLocalDataLocation
  uses for organisation "MidiGenesis", application "MidiGenesis Studio" (src/gui/main.cpp:21-22): Windows
  `%LOCALAPPDATA%\MidiGenesis\MidiGenesis Studio`, macOS `~/Library/Application Support/MidiGenesis/MidiGenesis Studio`,
  Linux `$XDG_DATA_HOME` (else `~/.local/share`) `/MidiGenesis/MidiGenesis Studio`. `qt::defaultKeyRingLedgerPath`
  delegates to it, so the panel no longer depends on the running program's application name.
- Rationale: the ws host cannot link QStandardPaths (dependency rule for src/cli_ws); one shared rule removes the drift.
- Alternatives: pass `--ledger` everywhere (a person would have to know the path).

## R4. Reconciling the saved key with the ring
- Decision: keep both stores separate and list the saved key as `saved_key {present, used}`.
- Rationale: merging would move a secret between stores silently and change MG-587's rollback; a listing is enough to
  see both and the rule (R2) says which one sends.
- Alternatives: import the saved key as a ring label on first listing (a silent write to the ring).

## R5. Routing persistence
- Decision: `RoutingTableStore::save` writes the `routing` group, syncs, reads back and compares JSON.
- Rationale: `saveRoutingTable` exists but returns nothing; a read-back is the cheapest proof that the edit persisted.
- Alternatives: a workspace-level routing table (changes the MG-484 per-user scope).
