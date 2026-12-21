# Contract: plan end tempo (MG-2550)

Plan JSON (MG-061 plan schema): optional number `tempo_end`, 40..200. Absent = steady tempo. Present and outside the
range or not a number: error `plan.tempo_end` ("tempo_end must be 40..200"). `planToJson` writes `tempo_end` after
`tempo` only when the plan has one.

Announcement (`ai::tempoAnnouncement`) when an end tempo is used:
`prompt tempo: accelerando <start> to <end> BPM (stated "<matched text>"[, clamped to 40-200 BPM])`.

Composer (`gen::composeSong`): `tempoEnd` set -> one tempo event at every bar start (formula in data-model.md); report
note `accelerando <start> to <end> BPM over <N> bars`.
