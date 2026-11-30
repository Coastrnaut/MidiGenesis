# Contract: `midigenesis/generators/motif_transforms.h` (namespace `mg::gen::motif`)

| Function | Parameters | Result |
|---|---|---|
| `validate(Figure)` | | ok or `motif.invalid` |
| `fromMotif(Motif)` | | consecutive notes, span = sum of durations |
| `place(Figure, start, ctx, tonicPitch)` | | notes in key |
| `expandIntervals(f, factor)` | factor in [1,4] | pitch transform, skips locked |
| `contractIntervals(f, factor)` | factor in [0.25,1] | pitch transform, skips locked |
| `rotatePitches(f, k)` | any k | pitch transform, skips locked |
| `rotateRhythm(f, k)` | any k | time transform, guarded |
| `fragment(f, first, count)` | first + count <= n, count >= 1 | structure, guarded |
| `recombine(a, b, splitA, splitB)` | 1 <= splitA <= nA, 1 <= splitB < nB | structure, guarded |
| `interpolate(f, maxFill)` | maxFill in [1,6] | structure; gaps after locked notes not filled |
| `displace(f, offset)` | 0 <= offset <= span | time, guarded |
| `augmentRational(f, p, q)` | 1 <= q <= p <= 8q, q <= 8 | time, guarded, exact |
| `diminishRational(f, p, q)` | 1 <= p <= q <= 8 | time, guarded, exact, >= 30 ticks |
| `progressiveRhythm(f, endFactor)` | [0.5, 2] | time, guarded |
| `reinterpretMeter(f, groups, unit)` | groups non-empty, each 1..8, unit >= 30 | dynamics, skips locked |
| `transformCatalog()` | | 12 `TransformInfo` |
| `registerMotifTransformStrategies(r)` | | appends 12 `motif_*` strategies |
