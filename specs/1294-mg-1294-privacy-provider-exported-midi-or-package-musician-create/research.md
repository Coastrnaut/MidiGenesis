# Research: MG-1294

## R1 Which host to drive
- Decision: `mg::studio::run(args, host, out, err, in)` (src/cli/studio/studio_core.h) with `host` a copy of
  `mg::wscli::studioHost()` (src/cli_ws/studio_host.h, the host of `midigenesis_ws`) whose `keyRing` is replaced by a
  planted in-memory vault (the `hostDouble` pattern of tests/cli/studio/keys/keys_cli_check.cpp). Every other member
  (`openProject`, `storeOpener`, `localModel`, `fluidSynth`) is the product's.
- Rationale: it is the only realise host that links the transport (mg_ws_cli links mg_qtsupport) and holds the key ring
  (MG-872) and the local model call (MG-1196). Replacing only the key ring keeps the fake key out of the person's real
  secure store. The `midigenesis` CLI and `midigenesis_studio_core` link only mg_core / mg_studio_cli and are kept
  network-free by the configure-time guards in src/CMakeLists.txt ("CLI must link only mg_core"; the mg_core link
  closure check).
- Alternatives: `mg::wscli::run` with the real host (would need a fake key in the real store; rejected); start
  `midigenesis_ws` as a child process (its counters could not be read from the test; rejected).

## R2 The egress probe
- Decision: before/after deltas of `mg::qt::transportCounters()` (attempts, hostLookups, networkObjects;
  include/midigenesis/qt/transport_counters.h) plus `MockHttpServer::connections`, read immediately around the one
  measured call.
- Rationale: MG-292 made these counters the agreed "no network" oracle; `guardedPostJson` counts every call before any
  policy check (src/qt/llm.cpp: `detail::countTransportAttempt()` is its first statement), so a refused attempt is still
  seen (FR-004 second plant). The stand-in's connection count catches a route that bypassed the guarded transport.
- Alternatives: an OS-level capture (not portable, needs privileges; rejected).

## R3 Provider set-up
- Decision: in the work dir, the per-user consent store (`ws::kConsentStoreEnv` pointed at `<work>/consent-store.json`,
  as tests/cli/studio/consent/consent_single_store.cpp does) holds a cloud grant for the song written through
  `mg::qt::ConsentStore` and a `mock` grant recorded with `studio consent record --project <dir> --scope mock
  --i-agree`; the planted vault holds the fake Claude key `sk-ant-test-fake-1294`; a `MockHttpServer` listens on
  127.0.0.1 (it registers its port as a planted stand-in). `MG_NO_LIVE_CALLS=1` in the test environment.
- Rationale: the most tempting state for an accidental send; everything stays on this computer; nothing is written to
  the person's real key store or consent store.
- Alternatives: no provider set up (proves less; kept as the extra offline run `ac01_offline`).

## R4 Planted failure routes
- Decision: the measured call is a "realise route" function in the test. The real route is `mg::wscli::run(snapshot)`.
  The planted routes run the same command and then, inside the same measured window, call `mg::qt::guardedPostJson`
  once: to the stand-in's URL (`plant_send`) or to `https://203.0.113.1/v1/messages` with offline network settings, which
  the policy refuses before any connection (`plant_refused`).
- Rationale: proves the probe sees one request in the realise window without adding a test switch to product code.
- Alternatives: a product-side hook in `cmdSnapshot` (src/cli/studio/studio_commands.cpp; adds a test switch for no
  product value; rejected).

## R5 Playable file
- Decision: `midi::readSmf(bytes)` (include/midigenesis/midi/smf.h) succeeds; the file has at least one track with a
  note-on, every track ends with end-of-track; the note-on count equals the envelope's `notes` when
  `output.overlap_rewrites` is 0 and is at least `notes - overlap_rewrites` otherwise. The writer's rewrites shorten or
  move same-pitch overlaps (`SmfExportReport::rewrites`, MG-891); the bound stays safe if a rewrite ever drops a note.
- Rationale: the product's own reader; the envelope's `notes` is the realised song's note count.

## R6 Fixtures
- Decision: the existing planted song `tests/fixtures/r6/main/songs/main-01.mgl` for the MGL input; a project directory
  made from it in the work dir with `openWorkspaceDirectory` + `readLegacy` + `importLegacy` (the `makeProject`
  pattern of song_cli_check.cpp) for the workspace input.
- Rationale: existing, deterministic, no copied music; no new fixture file.
