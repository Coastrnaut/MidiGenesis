# Quickstart: MG-3349

After a build with the studio (shared round), offscreen:

```
ctest --test-dir <build> -C Release -R "^(backlog\.mg3349\.ac01_difference_split|test_variant_generation_panel)$" -V
```

Expected: the existing MG-1073 cases pass unchanged; the new case shows the five splits of spec US1 after the unchanged "+A -R ~M notes, bars F-T" text, and the planted copy (`MG_TEST_PLANT=split-from-total`) is caught.
