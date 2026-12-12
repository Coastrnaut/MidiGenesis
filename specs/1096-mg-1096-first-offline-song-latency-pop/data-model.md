# Data model: MG-1096 first-song record

## FirstSongRecord (one per candidate SHA)
- `schema`: "mg.first_song_record/1"
- `candidate_sha`: 40-hex
- `journey`: JourneyResult
- `timing`: TimingRecord
- `human_task`: HumanTaskRow

## JourneyResult
- `status`: `passed` | `failed` | `not_run`
- `reason`: text (required unless passed), e.g. "network block unavailable", "predecessor missing: MG-1066"
- `block_mechanism`: "offline-probe watch" (named, FR-001)
- `probe_exit`: 0 | 1 | 2
- `spy_attempts`, `spy_host_lookups`, `spy_network_objects`: deltas; all 0 to pass
- `offline_announced`: bool (visible offline text seen)
- `steps`: ordered list of {name, status} for quick_start, offline_choice, pop_recipe, generate, audition, export
- `bars`: int <= 8
- `events_equal`: bool; `event_count`: int
- `audio_output`: "device" | "null" | "recording"

## TimingRecord
- `status`: `measured` | `not_measured`
- `reason`: required when not_measured
- `host_id`, `quiet_window_id`
- `samples`: list of {kind: cold|warm, generation_ms, render_ms, preview_ms, status: ok|failed, reason}
- `summary`: per phase {median_ms, max_ms} over warm ok samples
- `timed_equals_untimed`: bool (false fails the record)
- `target_first_sketch_s`: 60 (target only; no `achieved` field exists)

## HumanTaskRow
- `status`: `observed` | `not_evaluated` | `stale`
- `sha`, `time_min`, `help`, `kept_material`, `frustration`, `next_change` (owner text, never generated)

## Validation rules
- passed journey requires probe_exit 0, all spy deltas 0, offline_announced, events_equal, bars <= 8.
- measured timing requires host_id, quiet_window_id, >= 1 cold and the warm count, timed_equals_untimed.
- human_task.status observed requires sha == candidate_sha, else stale.

## QuietWindowRelease (input, written by the PM, read only)
- `window_id`, `host_id`, `start`, `end` (ISO-8601 with offset); the timing mode runs only when the current host equals
  `host_id` and the current time is inside [start, end); any missing field means "not measured: release incomplete".
