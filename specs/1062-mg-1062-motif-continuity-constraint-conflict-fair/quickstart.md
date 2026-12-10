# Quickstart: MG-1062

Build (build token), then (test token):

```text
ctest --preset agent-ninja-release -R "^(core\.motif_continuity|core\.region_context|core\.variant_jobs|evidence\.r8_kit_)" -j 8 --timeout 900
```

Expected: the motif check prints the placed relation, both conflicts and the octave-shift case; the kit test prints the
six paired attempts, the planted failures and the pair key location. No listening verdict is produced.
