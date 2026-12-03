# Quickstart: MG-634 validation

Build (slot): `cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 16`,
`cmake --preset windows-msvc-core`, `cmake --build --preset windows-msvc-core-release -j 16`.

1. Acceptance words: `midigenesis aliases --resolve "lofi"`, `... "boom bap"`, `... "pop"` -> presets lofi_hiphop,
   boom_bap, pop, `fallback:false`.
2. Fallback: `midigenesis aliases --resolve "a song about the sea"` -> `fallback:true`, announcement names
   progressive_trance.
3. Generate: `midigenesis generate --prompt "lofi hip hop" --seed 1 --out x.mid` prints
   `prompt preset: lofi_hiphop (matched "lofi hip hop")`.
4. Weights: `ctest --preset windows-msvc-release -R "core.preset_aliases|cli.aliases|cli.prompt_preset|cli.analyze_profile"`
   and the core-release equivalent for `core.preset_aliases` (57/57 presets weighted and reachable).
5. Analysis default: `midigenesis generate --preset house --seed 1 --out h.mid --project h.mgproj` then
   `midigenesis analyze h.mgproj` -> composite profile house, basis derived:techno, source project.
6. Regressions: `ctest --preset windows-msvc-release -R "analysis|genre|preset|cli\.|mcp\.|benchmark|lead|simple"`.
