# Quickstart: validate evidence round 2

From `docs/lab/paper`:
1. `python -I tools/integrate.py` — regenerates the master artifacts.
2. Read `validation-report.md`: expect reasons with >= 3 counted links >= 75 of 80, counted links >= 240, no-direct
   reasons <= 15, links without review = 0.
3. Spot-check `assertionoutline.md`: each reason shows an argument note.
4. `python -I -c "import json;d=json.load(open('ledger.json',encoding='utf-8'));print(sum(f['status'] in ('done','blocked') for f in d['features'] if 'RP-038'<=f['id']<='RP-117'))"` → 80.
5. From the worktree root: `ctest --preset windows-msvc-release -R "^(governance|docs)\."` unaffected (no product change).
