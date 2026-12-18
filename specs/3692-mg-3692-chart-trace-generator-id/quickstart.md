# Quickstart: MG-3692

Build Release (agent preset), then:

```text
ctest --preset agent-ninja-release -R "^core\.trace_generator$|^core\.edit_trace$|^cli\.chart_edit_trace$|^cli\.chart_replace$|^core\.chart_" --timeout 900
```

Expected: `trace_generator_check: OK` covering a fully declared write (single generator directive, every occurrence
stamped), a partly declared write (`write` kept), a declared replace scope, a morph with a catalogue strategy (`basis
ran`) and with an input policy (no generator), the refusals of the contract, byte-identical traces without a
declaration, and equal chart and MIDI bytes with and without a declaration.

Optional cross-check against MG-3691's reader (its branch): pass the declared write trace to
`review_evidence.gen171_provenance`; the label is `gen171`.
