# Quickstart: recipe lifecycle (MG-1069)

Offline, dev fixtures only, from the slot root after a Release build (`build/windows-msvc-ninja/Release`).

1. Compose evidence into a scratch run folder:
   `midigenesis recipes compose pop_first_sketch --seed 1 --out RUN/artifacts/pop-1.mid --manifest RUN/artifacts/pop-1.json`
   (seeds 1, 2, 3), then write `RUN/index.csv` (`path,bytes,sha256`).
2. Promote: `mg_evidence kit recipe-decide --table T.json --run-dir RUN --kind promote --recipe pop_first_sketch
   --version 1 --use-case pop_first_sketch --roles bass,lead --reviewer dev --date 2026-12-10 --out D1.json`
   → exit 0; `T.json` has one entry, grade `technical`, the "not listening-validated" label.
3. `midigenesis recipes status --table T.json` → the entry; `--use-case techno_bass` → no decision.
4. Planted refusals (each exit 5, `T.json` unchanged): change one byte of `pop-1.mid` (evidence_integrity);
   `--grade listening` (no_listening_evidence); `--score 9` (bad_request); `--kind demote` on a new use case (no_entry).
5. Callers and retirement: `mg_evidence kit recipe-callers --root FIX --recipe rock_first_sketch --version 1 --out C.json`;
   retire without `--migration` → callers_unmigrated; with an approval file and a paired run → status `retired`, and
   `midigenesis recipes show rock_first_sketch` still serves the document.

Tests: `ctest -R "recipe_lifecycle|r8_kit_recipe|recipes_status"`.
