# Contract: the docs command

`python -I manual/_env/docs.py <step> [--root DIR] [--lock FILE] [--licences FILE] [--wheels DIR]`

| Step | Does | Never does |
|---|---|---|
| `check-lock` | reads the lock and licence record, checks the wheel files present in the wheel folder against their hashes, prints findings | download, install, build |
| `fetch` | downloads only the locked prebuilt wheels into the wheel folder, refusing any hash mismatch | build, install into anything but the wheel folder |
| `build` | checks the Python version, creates `build/docs-env/`, installs from the wheel folder with no index and required hashes, runs Sphinx on `manual/` into `build/manual/html/` | download, call a compiler, CMake, CTest or a provider, write the ledgers, write outside `build/docs-env/` and `build/manual/` |

Exit codes: 0 done with no findings; 1 findings or build failure; 2 bad option or unreadable file.
Output: one line per finding, `<file>: <package>: <rule>: <plain message>`.
`check-lock` finishes in under 10 seconds.
