# Quickstart: MG-187

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|generators"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R mcp
```

Expected: `test_mcp_generators` passes (all registered strategies reachable with catalog-equal fingerprints, parameter and context
refusals, convenience tools, apply candidate with locks/revision enforced); `core.mcp_standalone` prints `MG-187 generators: ...`.

Manual: `generator.describe {"strategy":"arp_up"}`, then `generator.run {"strategy":"arp_up","seed":7,"chords":["C","Am"],
"bars":2,"params":[{"name":"gate","value":0.5}]}`; compare `provenance.fingerprint` across repeated calls.
