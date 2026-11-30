# Research: MG-179 Privacy and retention

Official Anthropic documentation re-verified on **2026-11-30** (register id S072). Living document:
re-verify at MG-181/MG-292; the disclosure shows the check date.

| Page | URL | Facts relied on (as read 2026-11-30) |
|---|---|---|
| API and data retention | https://platform.claude.com/docs/en/manage-claude/api-and-data-retention.md | Applies to the Claude API (`api.anthropic.com`) where Anthropic is the processor. Commitments: "Retained data is never used for model training without your express permission."; "Conversation content (your prompts and Claude's outputs) is not retained by default; the exception is Covered Models, which require 30-day retention." Covered Models are named on the page (certain Fable and Mythos models). Legacy zero data retention (ZDR) arrangements exist on request (prompts and responses not stored at rest after the response). Structured outputs: only the JSON schema is cached, up to 24 hours since last use (also strict tool use). "Retention regardless of arrangement": data may be retained where required by law or when flagged by trust and safety systems, "inputs and outputs for up to 2 years". Standard retention policy details are linked to the commercial data retention policy page (not opened; linked only). |

LM Studio (local): the server runs on the user's computer; data stays there under the user's own LM
Studio settings (MG-178 research). Remote compatible servers: MidiGenesis cannot know their retention.

## R1 What leaves the machine

- Decision: a minimal musical summary (tempo, meter, key, sections with bars/energy/chords, track
  roles with note counts/ranges/densities) replaces free text; title and track names withheld by
  default (track named "<role> <n>"); metadata never sent; cap 8 000 characters.
- Rationale: data minimisation (constitution III, VII); the musical facts are what the model needs.

## R2 Redaction patterns

- Decision: ordered regex passes: secrets (listed values, `sk-ant-...`, `Bearer <token>`,
  `x-api-key: ...`, `api[_-]?key[=:] ...`), e-mails, `file://` URLs, Windows drive paths (`C:\`, `C:/`),
  UNC paths, Unix home paths (`/home/`, `/Users/`, `~/`), then listed personal terms (case-insensitive,
  whole word, length >= 3). Placeholders `[secret]`, `[email]`, `[path]`, `[personal]` are themselves
  never matched, so redaction is idempotent. Slash chords (`C/G`), roman numerals (`V/V`) and meters
  (`4/4`) do not match any pattern.

## R3 Preview fidelity

- Decision: the preview calls the same body builders as the adapters (`buildMessagesBody`, new
  `buildChatCompletionsBody`) on the sanitised request; credential headers are listed with
  `[REDACTED]` and the credential source is not called.

## R4 Local retention

- Decision: off by default (0 days); 1..365 days when enabled; JSON per session in the per-user app
  data folder; purge by entry timestamp; delete session/all; session ids `[A-Za-z0-9_-]{1,64}`.
