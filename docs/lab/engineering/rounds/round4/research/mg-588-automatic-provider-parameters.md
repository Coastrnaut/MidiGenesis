# MG-588 Automatic provider parameters: research note

Sources:

- S1030: the List Models API reference
- S1032: the Claude models overview
- S1033: the Effort documentation

The full entries are in `docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md`. Each source was read once,
read-only, on 2026-12-01. No API request was made.

## Questions and findings

| Question | Finding | Source | Design consequence |
|---|---|---|---|
| Where do token limits come from? | The model list reports `max_input_tokens`, `max_tokens` and `capabilities` per model. The overview tells readers to query it. | S1030, S1032 | Provider metadata comes first. |
| What happens when a field is missing? | The overview tables give a context window and a maximum output per model. | S1032 | A cited family table, matched by the display-name family the provider reports (never by model id). Conservative defaults otherwise (200K context, 32K output). |
| Which effort is sensible? | Medium is the default of the newest Opus. High is the default on most other models. `max_tokens` includes thinking. | S1033 | Effort is "medium" when the model offers it, and not sent otherwise. The output cap per request is modest (8,192). |
| Is tool use model-specific? | All current models support tool use. | S1032 | Tool use is on for Claude. Local models use the server's flag, or on when the server does not report one. |

## Modest budget defaults (owner decision: modest, editable)

| Setting | Claude | Local |
|---|---|---|
| Output tokens per request | 8,192 | min(max(context/4, 8,192), 32,768); reasoning: min(max(context/2, 16,384), 32,768); at least max(1,024, context/4) left for input; 8,192 unknown (owner follow-up 2026-12-02, was 4,096) |
| Timeout | 120 s | 300 s (MG-178 first-token latency) |
| Requests per session | 50 | no limit |
| Tokens per session | 2,000,000 | no limit |

The output limit per request is also capped at a quarter of a known context. Every default can be overridden in the
Advanced section.

## Limitations

- The table describes the lineup on the access date. It is a fallback only, and the model list wins whenever it
  reports a value.
- No real model list was observed. MG-606 performs the first real connect, under an owner cap.
- The effect of effort on musical output quality is not measured here.
