# Quickstart: MG-2116

1. Build Release (agent preset), then `ctest --preset agent-ninja-release -R "^backlog\.cap_0500a\.ac01_velocity_arc_section_start$"`.
2. By hand (temp folder only): `midigenesis generate --preset <id> --seed 7 --form a:6,b:8,c:4 --out <tmp>/off.mid` and the same with
   `--velocity-arc phrase` give equal sha256; with `--velocity-arc section` the file differs and the report names the arc.
