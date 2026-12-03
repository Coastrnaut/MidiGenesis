> **Historical (round 1).** Specialized neural-model candidates were removed from active scope in round 2
> (MG-138). The entries are preserved in `docs/lab/engineering/rounds/archive/round1-neural-candidates.json`. Nothing here is used by
> the application, and no rights review or inference was ever performed.

# Optional model candidates (MG-063, MG-070..MG-074)

All candidates are **blocked**: no rights review has been performed, no weights downloaded, nothing
bundled (`models/manifests/candidates.json`). Each adapter in `src/qt/worker.cpp` refuses to connect unless
its manifest entry is owner-approved; protocol behaviour is verified only with the mock worker.

| Adapter | Candidate | Role in MidiGenesis | Facts the owner must verify before approval |
|---|---|---|---|
| `text2midi` | Text2midi (AMAAI-Lab) | text prompt → MIDI draft | exact revision, code license, weight license, training data provenance, permitted use |
| `midi_llm` | MIDI-LLM | text → MIDI tokens via an LLM-derived model | base-model license chain, tokenizer, weights terms, datasets |
| `midi_gpt` | MIDI-GPT (Metacreation Lab) | controllable track infilling | code vs weight terms (AutoCreator notes possible noncommercial weights — never default/bundled) |
| `anticipation` | Anticipatory Music Transformer | continuation / accompaniment | training-data questions flagged by AutoCreator; code and weight licenses |
| `magenta_rt` | Magenta RealTime | optional MIDI-conditioned **audio** preview only (not a MIDI generator) | weight license, intended use, runtime requirements |
| (planner) | Qwen-family LLM via a user-run local server | plan/critic text only | model license as served by the user; MidiGenesis bundles nothing |

Licence and provenance facts are intentionally not asserted here: they must be checked at the exact
revision chosen (AutoCreator §3). Until then real-validation sub-gates stay `blocked` in the ledger.

## What is implemented and tested (mock only)
- Versioned worker handshake, request/result, crash, timeout, cancellation, output limits (`test_worker_host`).
- Infill edits only the masked window of the selected track; continuation stays inside its window.
- Loopback LLM client with timeout/cancel/schema-failure handling and algorithmic offline fallback (`test_llm_client`).
