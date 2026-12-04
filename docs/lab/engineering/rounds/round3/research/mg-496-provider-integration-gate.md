# MG-496 Provider integration gate: research notes

Round 3 research note. New sources S793-S794, read live on 2026-12-01 as read-only page fetches (register:
`docs/lab/engineering/research/sources.json`, `docs/lab/engineering/research/source-register.md`). Reused: S584 (LM Studio tool use), S631 (Claude
handle tool calls), S651 (SQLite atomic commit), S792 (event history, MG-494).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S793 | Claude, Parallel tool use | Execution semantics; Disable parallel tool use | One response may hold several tool calls; order is the client's choice; all results return in one user message; parallel use can be limited to one call. | The client bounds calls per turn and turns per loop itself; the gate checks the bound for both providers. | Rely on the provider's limit. | `curatedToolLoopClaude/Qwen`: three calls in one turn -> `tool.too_many_calls`, nothing runs. |
| S794 | Fowler, Mocks Aren't Stubs | Test Doubles; State vs. Behavior Verification | Stubs return canned answers, spies record calls; verification concerns the system under test. | Scripted providers verify MidiGenesis's own state and calls only; the report keeps them apart from network and real-model evidence. | Count mock runs as model evidence. | `gateReport`: all exchanges mock, `real_provider_calls` 0, `real_smoke` owner_pending. |

Gate result of the agent run (scripted mocks; see `.autonomy/evidence/MG-496/`): 0 transport attempts, 0 host
lookups, 0 network objects; 8 Claude-like and 12 Qwen-like mock exchanges; refusals by consent (5), budget (1),
unknown tool (2), per-turn bound (2), locked track (1), stale base (1) and missing propose grant (1); every durable
record identical after reopen. These counts describe the protocol test only.

Limitations: no real Claude or LM Studio/Qwen call was made; real latency, billing, tool-selection quality and
streaming behaviour are untested here. The real smoke (MG-181 smoke tool against a real endpoint) needs the owner's
approval of consent and spend and is recorded as owner-pending.
