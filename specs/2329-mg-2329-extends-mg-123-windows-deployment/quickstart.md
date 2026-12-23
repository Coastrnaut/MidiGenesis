# Quickstart: MG-2329

Regex: `^(backlog\.r8_056\.ac01|backlog\.cap_0270\.ac05_packaged_start_smoke|test_layered_roll_accel|test_render_fallback|core\.pianoroll_backend)$`

Manual check on a built tree: `midigenesis_studio --smoke-roll --no-gl` prints the software line with frames >= 1 and contexts 0, and exits 0.
