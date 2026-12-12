# Contract: hook checks (MG-1056), include/midigenesis/analysis/hook_checks.h

- `inline constexpr const char* kHooksSchema = "midigenesis.hooks/1";`
- `struct HookRequest { int count = 3; int bars = 2; int startBar = 0; gen::Context ctx; std::uint64_t seed = 1;
  std::optional<int> low, high; };`
- `Result<HookSet> generateHooks(const HookRequest&)` - errors hooks.count/bars/range/start.
- `HookCandidate checkHook(std::vector<Note> notes, const HookRequest&, const std::vector<HookCandidate>& earlier)` -
  findings in order: hook.length, hook.too_few, hook.bounds (one per note), hook.identical, then advisory
  hook.phrase, hook.rhythm, hook.contour, hook.repetition, hook.strong_beat_chord_tones.
- `Status keepHook(HookSet&, int index)` - index -1 keeps none.
- `Json toJson(const HookSet&)` - `{schema, requested, produced, rejected, range{low, high, declared: true, note:
  "declared range; not a singability guarantee"}, candidates[{index, engine, seed, valid, notes[{start, duration,
  pitch, velocity}], findings}], rejected_candidates[...], kept}`.
