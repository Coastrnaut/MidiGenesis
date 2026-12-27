# Quickstart: MG-1568

After the shared build: `ctest --test-dir <build> -C Release -R "^(backlog\.cap_0200\.ac02_fit_selected_clip|core\.pianoroll_clip_fit)$" -V`. Expected: both pass; the plant (whole-song fit) is reported as caught.
