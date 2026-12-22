# Research: MG-1405 (AC-4)

- Today (MG-2603, src/ai/ai.cpp applyTempoWords): slow -> preset tempoMin, fast -> tempoMax, moderate -> tempoDefault;
  "upbeat" is in the fast list. Callers: CLI requestFrom and the two announcement blocks of cmdGenerate
  (src/cli/main.cpp), and the lab arm generateLikeCli (src/evolution/lab_commands.cpp), which replays recorded
  experiment prompts.
- Decision (lead correction 2026-12-22, replacing the implement-time "earlier" value): a missing `tempo_words` is the
  MG-2603 route; `"ranges"` selects the new route; other values are lab.usage.tempo_words. New requests carry the stamp
  from creation: the C++ ArmRequest default member value is `"ranges"`, so the studio lab command (another slot's file,
  not changed) builds stamped requests and P-text stays equal to `generate --prompt` (cli.r6_studio_lab_commands).
  Stored requests come back through `armRequestFromManifest`, which leaves a missing field missing, and the manifest
  writes `tempo_words` only when present, so a replay of a stored request is byte-identical (MIDI and JSON).
  Rationale: the standing rule "a missing field means the old route; only new requests get the new behaviour".
  Alternatives: a studio `--tempo-words` option (rejected: slot 3's file; the default stamp needs no studio change);
  stamping inside runArm (rejected: runArm cannot tell a new request from a stored one).
- Decision: `generate --prompt --project` stores `tempoWords: "ranges"` in the project metadata, the stamp of that
  side; the saved request already holds the resolved tempo, so no reader changes.
- Decision: value = clamp(preset value, range) so the genre still shapes the tempo inside the range.
  Alternative: the range midpoint (rejected: ignores the genre).
- Decision: only "upbeat" becomes its own kind; "up-tempo"/"uptempo" stay fast (clarification 3).
- Decision: note text `prompt tempo: 70 BPM (tempo word "slow": the 60-80 BPM range, preset lofi_hiphop 60-84 BPM)`.
- Stored project requests carry the numeric tempo, so `reproduce`/replay paths are unchanged without any field.
