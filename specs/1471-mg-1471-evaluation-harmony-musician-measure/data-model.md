# Data model: MG-1471

- `LineFinding { kind; std::string partA, partB; int pitchA, pitchB; std::string interval; Tick tick; int bar; int beat;
  std::string section, sectionA, sectionB; bool boundary; std::string fromSection, toSection; }` — `kind` in {clash, unison_doubling, octave_doubling};
  bar and beat 1-based; `section` is "(none)" outside every section; `boundary == (sectionA != sectionB)`; `fromSection`/`toSection` are the two start sections in time order (FR-003).
- `ClashReport { std::vector<LineFinding> findings; int clashes, unisonDoublings, octaveDoublings; }`.
- Order: tick, then part A's track index, then part B's, then pitch A, then pitch B.
