# Quickstart: The critique check compares a sentence with the right finding (MG-4291)

Build and run the tests named in tasks.md, then with a build of this branch:

```text
midigenesis_ws studio critique run --input tests/fixtures/r6/main/songs/main-05.mgl --json
midigenesis_ws studio critique check --critique wrong-bar.txt --input tests/fixtures/r6/main/songs/main-05.mgl --sources --json
```

`wrong-bar.txt` holds "harmony.dissonance_rate is 0.195 in bar 17." Expected: contradicted, reason `locator`. With "bar 16": supported, source "bar 16".
