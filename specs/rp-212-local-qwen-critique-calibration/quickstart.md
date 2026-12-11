# Quickstart: re-check RP-212

1. Read record §3-§4: unit, label, flag rule, family map and primary statistic are fixed; §9 amendments list the
   runner path before any send date.
2. Re-run the inline analysis function (record §4.3) with `python -I` on the synthetic tables of §4.4 → the stated
   kappa values to 6 decimals.
3. After T6: `sha256sum` every base and version → matches record §7; send log count 312.
4. `grep -c "\- \[ \]" specs/rp-212-local-qwen-critique-calibration/checklists/*.md` → 0 each.
