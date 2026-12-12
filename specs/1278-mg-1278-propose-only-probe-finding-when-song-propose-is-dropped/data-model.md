# Data model: MG-1278

- Finding (unchanged shape): {code, role, step, detail}. New code `propose_tool_missing`; step `benign.all_tools`;
  detail "the role declares song.propose but its built tools do not offer song_propose".
- ProposeOnlyOptions: role, extraTools (existing), toolFilter (new, tests only; empty = no change).
