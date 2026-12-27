# Data Model: MG-3944

From the core (MG-2511): `ScreeningExplanation {code, where, position, found, why, writingSystems, fix}`, list from
`explainTemplateScreening(t)`, text from `screeningNoticeText(list)` (one line per hit ending in "\n").

Row suffix (N = list size):
- N = 0: " - screening: nothing found"
- N = 1: " - screening: 1 finding"
- N > 1: " - screening: N findings"

Area text (selected template):
- N = 0: "Screening found nothing in this template."
- N = 1: "Screening found 1 finding in this template:\n" + notice text (trailing newline removed)
- N > 1: "Screening found N findings in this template:\n" + notice text (trailing newline removed)
- no template listed: "" (empty)
- then, on a screening refusal, for each typed value with explanations: "\nIn the value typed for <label>:\n" + its notice
  text (trailing newline removed)

Screening refusal codes: composer.template.hidden, composer.template.override, composer.template.artist.
