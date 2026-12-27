# Research: MG-1361

## R1 Catching 20 ms without elevation
- Decision: keep table sampling (5 ms) and prove it with a planted 20 ms helper plus a reported largest gap.
- Rationale: event capture (ETW kernel network, pktmon) needs administrator rights; MG-1343 owns packet capture.
- Alternatives: in-process socket hooks (rejected: miss child processes and native code paths).

## R2 Claude timeout rate
- Decision: 60 s + output/30 tokens per second, 120..600 s.
- Rationale: conservative assumed generation rate keeps long answers inside the limit; 600 s is the settings maximum.
- Alternatives: streaming with an idle timeout (rejected here: a transport change outside this id).

## R3 Capability check shape
- Decision: one tiny request after approval, local only, 16 output tokens.
- Rationale: support is then known before the first real request; local servers cost nothing; Claude support is
  documented in the capability table.
- Alternatives: reading only the model list (kept for tools when listed; schemas are not listed).

## R4 Split
- Decision: three parts in disjoint areas (tooling, core, Qt+window).
