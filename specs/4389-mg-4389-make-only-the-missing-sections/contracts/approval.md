# Contract: what a person would approve if missing parts came from an AI (MG-4389)

**Not built with this feature, and not planned now** (lead's decision, 2026-12-23). No command and no window makes a song part by part with an AI today. This page fixes what the first one that does must ask, so that `compose.continue.ai` is not lifted without it. The text that is sent for a part today (`windowRequestText`: part, track, role, section, bars and
one instruction) is not changed here; a text that also shows the finished sections would be a new text, and needs the approval below like any other.

A continuation is a **new send**. The approval of the first run does not cover it.

**Shown before anything is sent, and approved as one plan**

1. The AI and the way to it (account or program), the model and the effort.
2. The list of the missing parts, one request each, and the full text of every request, readable before the answer.
3. What each text holds of the song: nothing, bars and track names, or notes of the finished sections. Private marks and locks are asked at this moment, not taken from the first run.
4. The most requests that can be made, corrections of invalid answers included, and the most tokens and money. Automatic repeats of a failed request: 0.
5. What happens at a limit: the song stops again, what was written stays, and nothing goes on by itself.

**Binding**

- The approval holds for exactly these texts (fingerprint of each), this model, this way and these limits. A text with another fingerprint is not sent.
- A finished part is never requested again and never overwritten by an answer.
- A request whose outcome is not known is not sent again without a question of its own (the rule of MG-4409).
- A usage figure that is not known counts as unknown, never as 0 %.
- If the answer is no, or Offline is chosen, nothing is sent, and the built-in engines do not write the parts in the AI's place unless the person asks for that.
- The owner's consent sentences stay as they are; the plan is shown beside them.
