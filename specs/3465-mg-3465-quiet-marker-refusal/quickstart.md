# Quickstart: MG-3465

```text
ctest -C Release -R "^governance\.(gate_quiet|build_token|gate_unknown_option)$" --output-on-failure
```

Expected: `gate_quiet: OK`, and build_token and gate_unknown_option pass as before.

## Evidence

(filled in at implement)
