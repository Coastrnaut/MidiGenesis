# MG-3631 plan

Technical context: C++20, Qt-free core beside the MG-3629 controller (src/workspace/replay_cache.cpp, include/midigenesis/workspace/replay_cache.h). One JSON entry per key digest under `entries/`, written with the durable atomic writer; `failed/` keeps replaced failure records; `quarantine/` keeps damaged entries with a reason file. A `CachingExecutor` wraps any controller executor, so the cache never changes the controller's decision rules: a hit returns the stored observation marked cached; a miss evaluates and stores.

Constitution check: Principle II (offline, deterministic, Qt-free core), VII (provenance: full key kept in every entry). Pass.

Tests: `core.replay_cache` (cold, warm and resumed agreement through the controller; every key field forces a miss; damaged, renamed and mismatching entries quarantined; incomplete key refused; 001 wrong source never hits while the MIDI-only entry is shared; failed write keeps the original; failed and partial records distinguishable).
