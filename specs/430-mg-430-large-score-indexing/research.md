# Research: MG-430 Large-score indexing

- **Decision**: Keep the static sorted-by-start interval index with block summaries (max end) and add block pitch
  spans. **Rationale**: the scene is immutable and rebuilt per song change, so a static structure with binary
  search is simpler and cache-friendlier than a dynamic interval tree; block skipping gives the pitch dimension a
  cheap filter (interval query structures, S669). **Alternatives**: centered interval tree (pointer-heavy),
  per-pitch lists (128 x tracks small arrays, complex merging), R-tree (overkill).
- **Decision**: Hash index for note IDs. **Rationale**: drawnNotes/previews look up per visible note.
- **Decision**: Cache background/grid commands (bounded LRU 16) rather than pixmaps. **Rationale**: keeps the
  backend-neutral draw-list contract (same output on every backend) while avoiding recomputation; Qt's painting
  guidance favours reducing per-frame work and caching static content (S668). **Alternatives**: QPixmapCache of the
  grid (raster-only; breaks command equality for the GL path).
- **Decision**: Measure, do not assume: sanity bounds in CTest, real distributions in evidence.
