# Research: MG-1287

- Decision: render with `audio::renderRegion(side, opt, first, count)`. Rationale: MG-519 guarantees the slice equals
  the same frames of `render()`, and it allocates only the passage. Alternative: render the whole side and cut (memory
  proportional to the song, rejected).
- Decision: passage bytes = frames x channels x 4 (float samples), computed before rendering and compared with the
  limit. Rationale: exact, cheap, refuses before any allocation. Alternative: render and measure (wastes memory, rejected).
- Decision: peak and steady memory from `mg::platform::processMemory()` (peakPrivateBytes, privateBytes after the
  render); `memoryKnown = false` when the platform reports nothing. Rationale: the seam already exists in mg_core for
  all three platforms. Alternative: an allocator counter (intrusive, rejected).
- Decision: cache scope `audition:<A|B>`, revision = revisionHash of the side, region = the frame slice. Rationale: the
  MG-518 key already separates material, region and settings. Alternative: no cache (repeat renders; kept as the
  no-cache path).
- Decision: bar range to frames: start tick = barToTick(from-1), end tick = barToTick(to); seconds through the side's
  time map; frames = round(seconds x rate), clamped to `renderFrames` of the side.
