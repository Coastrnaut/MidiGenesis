# Quickstart: check MG-1196

1. Build Release (through the build token).
2. `ctest -R "^cli\.studio\.critique|^(governance|docs)\."` through the test token; all pass.
3. On each dev fixture song, compare `studio critique facts --song <f>` with the runner's facts text: identical.
4. With the loopback stand-in server: `studio critique s5a --song <f> --out <dir>` writes the three files; the
   `system` field equals the S5a text; `hashes.json` matches the files.
5. With base URL `http://example.invalid:1234`: refused, no connection opened.
