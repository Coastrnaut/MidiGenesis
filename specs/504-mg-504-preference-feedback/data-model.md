# Data model: MG-504 Preference feedback

## Choice event `candidate.preference` (subject = task id)
{schema mg.candidate.preference/1, first (record hash), second (record hash, != first, same task), choice
first|second|no_preference, reason (0..500 bytes, one line, no key-shaped text), actor "user"}. Identity = event id.

## Reset event `candidate.preference.reset` (subject = task id)
{schema mg.candidate.preference.reset/1, retired (count of active choices), actor "user"}.

## Active choices
The task's choice events after its latest reset event, oldest first.

## PreferenceSummary (derived)
tallies per stored candidate of the task (chosen, not chosen, no preference), number of active choices, Bradley-Terry
fit (strength, standard error, sufficiency none|insufficient|sufficient, data label), plain text.
