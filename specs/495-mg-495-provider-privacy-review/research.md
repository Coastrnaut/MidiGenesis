# Research: MG-495 Provider privacy review

All pages fetched read-only on 2026-11-30; full entries S414..S419 in `docs/research/sources.json`.

## R1 Anthropic retention statements conflict in wording
- Decision: disclose S414 ("not retained by default" except Covered Models; Legacy ZDR by arrangement; schemas 24 h;
  flagged up to 2 years) and S415 ("deleted within 30 days" for API customers; classification scores up to 7 years;
  feedback 5 years) side by side; effective retention per request = unknown to MidiGenesis.
- Alternatives: pick the more favourable statement (rejected: would be a blanket claim).

## R2 Terms
- Decision: summarise S416 (customer owns outputs, no training on customer content, DPA) as Anthropic's terms for the
  user's own agreement; MidiGenesis is not a party and cannot see the user's arrangement.

## R3 Local server
- Decision: attribute "chat data stays on the device" to LM Studio (S417); disclose LAN exposure (S418) and MCP
  forwarding settings (S419); state that MidiGenesis cannot verify which server listens on 127.0.0.1:1234 or what it
  logs; retention unknown.

## R4 Current in-app disclosure (read-only audit of src/ai/privacy.cpp, MG-179)
- Finding: Claude facts match S414 but omit S415's 30-day commercial statement and Covered Model naming dependence;
  local summary says requests "stay on this computer", which is stronger than documented behaviour (proxy/MCP/LAN).
- Decision: follow-ups for MG-487/MG-486/MG-576; no code change in MG-495.

## R5 Blanket-claim rule
- Decision: phrase list, allowed only on a line with a source ID and an attribution verb or quotation, or inside
  the review's `## Forbidden claims` section.
