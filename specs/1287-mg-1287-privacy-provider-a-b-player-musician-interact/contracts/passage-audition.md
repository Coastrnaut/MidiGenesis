# Contract: passage audition (MG-1287)

`Result<PassageAudition> auditionPassage(const AbPair& pair, AbSide side, int fromBar, int toBar, std::uint64_t limitBytes,
const audio::RenderOptions& opt = {}, RenderCache* cache = nullptr)`

- Pure apart from rendering into memory and reading process memory; Qt-free; no network; inputs unchanged.
- Errors: `ab.audition.bars` (bad range, nothing rendered), `ab.audition.budget` (passage bytes above limitBytes; message
  names both in MB; nothing rendered), render errors (`audio.*`).
- The audio equals frames [firstFrame, firstFrame + frames) of `audio::render(side)` sample for sample.
- With a cache: key scope `audition:A|B`; a repeat of the same passage returns `reused = true` without rendering.
- `text` example: "Auditioned bars 3-4 of B (2.00-4.00 s, 88200 frames, 0.7 MB of audio, limit 256 MB); peak memory
  41.2 MB, steady memory 38.0 MB; 0.7 MB kept for repeats." Unknown memory reads "memory use not known on this computer".
