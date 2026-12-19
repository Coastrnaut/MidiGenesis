# Quickstart: MG-3743

1. `midigenesis generate --prompt "dark industrial metal at 140 bpm in E minor" --seed 5 --bars 24 --out g.mid`
   prints `prompt preset: industrial_metal (matched "industrial metal")`.
2. `midigenesis generate --prompt "punk at 150 bpm" --seed 1 --out p.mid` prints the fallback notice ending
   `"punk" names no preset (did you mean rock?)`; `midigenesis adherence p.mid --prompt "punk at 150 bpm"` has a
   failed genre item with a reason and a score below 1.0.
3. `ctest --preset agent-ninja-release -R "core\.(genre_presets|preset_aliases|genre_preset_industrial_mg3743)|cli\.presets_unchanged_mg3743"`.
