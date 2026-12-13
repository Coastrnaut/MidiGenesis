# Contract: Find a genre profile by text and metre

`midigenesis presets [--search TEXT] [--meter N/D]`

- Each line: id, family, metre, default tempo, name and, for older ones, `historical`, separated by tabs. Last line: `N presets`.
- Exit 0, also for `0 presets`. Exit 2: a word without an option, an empty `--search`, a `--meter` that is not N/D.
