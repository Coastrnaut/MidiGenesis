# Quickstart: check that a paid answer of another model is kept

All checks use stand-ins; nothing is sent to a provider. After a Release build:

```text
ctest --preset agent-ninja-release -R "mg_4969|r6_pin_model|api_verb_route|mg_4131|served_model" -j 8
```

Expected: all pass. See [contracts/texts.md](contracts/texts.md) for the texts.

By hand, with the stand-in for the service answering as another model: change a marked part with AI, open AI activity and look at "Refused AI answers". The entry names both models and opens to its notes. Asking again sends nothing.

Planted faults: `C:/GIT/MidiGenesis-tmp/w-4802/plants/*-4969-*.patch`; each turns one test red and is taken back afterwards.
