# Quickstart: Song factory post-step (MG-3657)

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Unit: `ctest --preset agent-ninja-release -R "^analysis\.factory_judge"` — every guard's planted fail and pass.
3. CLI: `ctest --preset agent-ninja-release -R "^cli\.factory_post$"`.
4. By hand:
   - `midigenesis factory record init out/f/002 --header header.json` (a dev `mg.factory.song/1` header)
   - `midigenesis factory post tests/fixtures/chart/funk-002.mgchart --dialect funk --song out/f/002 --json`
   - compare `out/f/002/attempt-1/song.mid` with `midigenesis midi-export tests/fixtures/chart/funk-002.mgchart --dialect funk --out x.mid`
   - `midigenesis factory state out/f/002` → exit 0 or 5 (held); `factory record check out/f/002` → exit 0; edit `attempt-1/chart.mgchart`; check again → exit 5
     `factory.record_mismatch`.
