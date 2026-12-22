# Research: host-supplied optional arm (MG-1341)

## R1. Where the backend comes from

- Decision: a trailing `Host::providerClient` hook (studio_core.h), the pattern of `localModel` (MG-1196) and
  `fluidSynth` (MG-1140): the host owns anything that would need network or platform code; the library stays clean.
- Alternatives: a new provider class in mg_core (would bring transport code into the core; refused by constitution II).

## R2. Keeping other commands away from host backends

- Decision: overload `resolveProvider(spec, const Host*)`; the one-argument form (studio_song.cpp:391,
  studio_critique.cpp:209, studio_album_bible.cpp:51, mcp studio_roles.cpp:161) returns
  `studio.provider.host_unavailable` for `host:`. Only studio_provider.cpp's commands pass `inv.host`.
- Rationale: one reviewed entry point; widening to other commands is a later id.

## R3. Labels

- Decision: live is true only when the client declares live AND its provider's `isMock()` is false; a declared-live
  mock is refused (`label_mismatch`) before consent is even asked. The manifest's `is_mock` comes from the provider
  object, never from the declaration.
- Rationale: acceptance plant "mock relabelled live".

## R4. Consent bypass plant

- Decision: the test drives `studio provider send` through `studio::run(args, host, ...)` exactly as the hosts do and
  also checks the command table has no option that skips consent (the schema of `provider send` lists no such
  parameter); the fixture counts requests, and 0 is required without consent.

## R5. Arm records

- Decision: `mg.evidence.arm_cell/1` JSONL: {cell, arm, arm_kind default|optional, route offline|mock|replay|fixture|
  host_live, backend, backend_available bool, label mock|replay|fixture|live|offline, outcome pass|fail|not_run}.
  Missing arm fields → default arm (old route). `cli_backend.h` (MG-1221) validates a different record (api/cli cells)
  and is not changed.
