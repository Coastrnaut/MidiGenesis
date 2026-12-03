# Data model: MG-642

- **Preflight** (`preflight.json`): `schema mg.real.production.preflight/1`, mock, hard_cap_usd, cap_usd (clamped),
  committed_usd, remaining_usd, budget_usd, allowance_usd, stop_line_usd (0.8 x allowance), album {requested, included,
  reason, worst_usd}, stages [{key, title, lane, max_output_tokens, repair_turns, worst_usd_per_turn, worst_usd,
  input_bound_tokens}], claude_worst_usd, verdict accepted|refused, reasons [].
- **Work state** (`<work>/production.json`): campaign id, label, created utc. Song workspace `<work>/song.sqlite`.
- **Stage output** (campaign result blob, JSON): S0 {spec}; S1/S2 {usable, mgl, reasons}; S1.5 lint report; S3
  {variants [{id, plan, seed, ok, bars, tracks, notes, score_hash, errors}]}; S4 {variants [{id, guards{...},
  flags[], facts[]}]}; S5a {usable, text (bounded 4000 bytes), parsed}; S5b {usable, changes[], reasons}; S6 {revised {usable, mgl, reasons},
  ranking [], top [a, b]}; S7a/S7b {pick, confidence, invalid_code}; S8 {selected, judge_outcome, files [{name,
  sha256, bytes}]}; AB {usable, bible}.
- **Summary** (`summary.json`): `schema mg.real.production.summary/1`, mock, note, approval, models, cap figures
  before/after, campaign report, view totals per lane, held [{request, step, reason, dispatched}], song {source
  campaign|offline_finish|none, announcement, files, committed_revision}, stages [{key, state, turns, usable,
  guards}], wire totals per lane (sends, charged, tokens, halted), mock_adapter_calls (mock only; the SC-002/003
  counter), exit.
- State transitions follow MG-633 (pending -> decided | held | failed | abandoned).
