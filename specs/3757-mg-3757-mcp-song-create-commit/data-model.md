# Data model: MG-3757

- SessionSong: id (`g_` + 32 lowercase hex), title (1..200 chars), store (memory), service, proposals (<= session
  candidate limit).
- SongProposal: id (`q_` + 32 lowercase hex), baseToken, envelope, transaction JSON, diff summary.
- States: proposal created by revise -> removed by a successful commit; kept after a refused commit; removed with the
  session.
