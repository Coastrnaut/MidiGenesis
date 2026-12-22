# Contract: studio replay --require-build (MG-2669)

`studio replay --transcript T --seed S --clock C [--dry-run] --require-build`

1. Read and parse T (parse errors unchanged).
2. If `require_build` and `header.build != this build` (or absent): fail `studio.replay.build`, exit 7; no line runs, no
   branch or version is created.
3. Otherwise the MG-697 replay, with a byte-identical result.
