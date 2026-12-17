# Research: MG-3653

## R1 Random generator
- **Decision**: splitmix64 (state += 0x9E3779B97F4A7C15, then mixing). It draws integers by `next() % n` and makes choices by index. A pool brief's seed is the mix of (pool seed XOR n * 0xD1B54A32D192ED03).
- **Rationale**: it is the same on every platform and compiler. std::uniform_int_distribution is not specified the same way across standard libraries.
- **Alternatives considered**: std::mt19937_64 with std distributions (not portable); a hash of the field name per field (more code, no gain).

## R2 Canonical JSON and hash
- **Decision**: `Json::dump()` (sorted keys, no spaces), with sha256 taken over the dump of the brief without `sha256`. The pool hash is taken over the pool dump without its `sha256`, with the briefs including their own hashes.
- **Rationale**: this is the same canonical form MG-3602 uses for `mg.brief/1`.

## R3 Profile data
- **Decision**: new per-profile tables, written for the product:
  - tempo range;
  - metres with weights;
  - groove families with preferred front lanes and lead lanes;
  - density words;
  - form shapes (section names and bar choices);
  - title word lists (adjective and noun);
  - surprise and ending templates with lane slots.

  Lanes and modes come from `ai::brief::findProfile` (funk@1, industrial_metal@1).
- **Rationale**: the harness's tables are private, and the owner forbids copying them. The shape (fields and ranges) is public knowledge from the research notes.

## R4 Near-duplicate pockets
- **Decision**: take the set of hit steps (X x O o) over the full grid. Two grids are near when their lengths are equal, the first has at least 3 hits, and for some rotation s the size of the symmetric difference is at most 1.
- **Rationale**: it matches the earlier checker's documented rule (rotation within one hit).

## R5 Hook notes
- **Decision**: the hook root octave is placed so that the tonic sits in 48..59 for bass-range leads and 60..71 for the others. The notes are 3-5 scale degrees from 1..9, plus one top note a step or two above the highest. Lengths in steps come from {1,2,3,4,6,8} (compound metres: {3,6}).
- **Rationale**: it is simple and checkable (each note's pitch class is in the scale).
