# Data model: MG-1276

RealisationOptions { dryPlan (bool), workers (int, default 4) }
TrackScore { track, role, outcome (concurrent arm: MG-373 outcome name; single arm: "merged"/"quarantined"), notes,
  chordToneTime (optional; absent for percussion) }
MergeCheckResult { ran (bool), findings (count), keys (sorted) }
ArmReport { arm ("concurrent" | "single"), plannedCalls, calls, tracks (score order = plan track order), mergeCheck }
RealisationReport { planHash (sha256 of the plan text), dryPlan, concurrent, single, digest() }

Request text per job: "mg.realise/1 arm=<arm> tracks=<comma list>" plus the plan's section/chord summary; mock
providers reply with an mg.role.result/1 document. Refusals: orch.realise.not_offline, orch.realise.plan,
orch.realise.no_tracks.
