# Research: MG-166 MGL robustness

## R-166-1 Fuzzing approach
- **Decision**: deterministic mutation fuzzing (byte flips, span delete/duplicate/swap, dictionary token insertion, extreme
  numbers, nesting, truncation, line repetition) over a seed corpus of real plans, plus a hand-written adversarial library.
- **Rationale**: grammar-aware dictionary mutation of valid seeds reaches deep parser/compiler states quickly (the approach of
  AFL-style dictionaries and libFuzzer `-dict`, documented in the LLVM libFuzzer docs and Zalewski's AFL technical notes) while
  staying reproducible and dependency-free on MSVC.
- **Alternatives**: libFuzzer/AFL with sanitizers — not available offline in the native MSVC toolchain policy; coverage
  guidance would be a future CI addition.
- **Limitation**: no coverage guidance; findings are bounded by seed diversity and campaign length (documented).

## R-166-2 Terminal-safe diagnostics
- **Decision**: escape C0 controls, DEL, invalid UTF-8 and bidi controls; bound field length.
- **Rationale**: ANSI escape injection and Trojan-Source style bidi reordering (Boucher & Anderson, "Trojan Source", 2021,
  CVE-2021-42574) affect terminals and editors that display diagnostics.

## R-166-3 Bounds
- **Decision**: per-input wall-clock budget, ≤ 101 diagnostics per stage (existing sink limit), note budget for compile.

Provenance: standard testing techniques; nothing novel claimed.
