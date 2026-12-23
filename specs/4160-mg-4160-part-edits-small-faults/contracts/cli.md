# CLI contract: MG-4160

## mgl fill PLAN PROJECT --track T --before S [--bars N] [--seed N] (--dry-run | --out-plan P --out-project J)
- New: when the part has PARAMs the fill engine lacks, stderr `note: [mgl.fill.params_left_out] the fill engine
  '<engine>' does not take <names>; the fill bars were made without them and the part keeps them`, and the receipt
  holds `"paramsLeftOut": [..]`. Exit 0. Otherwise output unchanged.

## mgl patch: replace_motif
- `"R"` in `motif` is a rest, as `"r"`. Output project byte-identical to the `r` spelling.

## mgl compile PLAN --out F.mid [--base B] [--seed-keys name|position]
- `--seed-keys` default `name` (output unchanged). Bad value: usage error, exit 2, nothing written.
- With `--base` in name mode: stderr `warning: [mgl.compile.part_renamed] ...` once per renamed place, before the file is
  written. Exit 0.
