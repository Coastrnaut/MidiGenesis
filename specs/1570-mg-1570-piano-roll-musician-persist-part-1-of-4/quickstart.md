# Quickstart: MG-1570

After the shared build: `ctest --test-dir <build> -C Release -R "^(backlog\.cap_0201\.(ac02_copy_keeps_exact_ticks|ac03_duplicate_phrase_one_undo|ac06_scale_fold_rows)|core\.pianoroll_scale_rows)$" -V`. Expected: all pass; each plant is reported as caught.
