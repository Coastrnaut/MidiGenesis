# Quickstart: MG-4120

```powershell
ctest --preset agent-ninja-release -R "^ws\.mg4120_|^cli\.ws\.mg4120_title_chain$" --output-on-failure
```

Expected: `ws.mg4120_title_merge` prints "PF-1 today's merge: ... (caught)" and ends `mg4120_title_merge_check: OK`;
`cli.ws.mg4120_title_chain` ends `mg4120_title_chain: OK`.

By hand: `midigenesis_ws create out/s --title "Song 1"`, `midigenesis_ws compose out/s --brief "a slow waltz titled
\"Glass Harbour\"" --rounds 0 --json`, promote the reported proposal with `--apply`, then `export out/s --out s.mid`: the
file names the song "Glass Harbour".
