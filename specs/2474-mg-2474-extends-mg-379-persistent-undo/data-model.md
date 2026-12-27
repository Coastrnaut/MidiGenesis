# Data Model: MG-2474

No product data changes. Test-only records:
- `Step { std::string label; Composition before, after; }` - the oracle of each gesture.
- `Playable { std::vector<std::uint8_t> smf; std::string fields; }` - export bytes and a canonical field dump
  (tempo map, meter, programs, channels, notes sorted by track, start, pitch).
