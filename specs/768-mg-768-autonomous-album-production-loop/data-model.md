# Data model (MG-768)

- AlbumRunOptions: album brief (bible, relation plan, order), track plans, scripts (mock), provider, budget, stop,
  passes 1..10 (default 3), album patience >= 1 (default 1), seed.
- AlbumRun: outcome, passes, track runs, budget split, album checks per pass, held constraints, repairs, branch,
  final revision, log run.
- AlbumRepair: pass, track, fault code (MG-763 album family), accepted, reason (accepted|held_broken|lock|not_better).
