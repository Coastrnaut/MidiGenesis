# Data model: The critique check compares a sentence with the right finding (MG-4291)

## Located fact

| Member | Meaning | When missing |
|---|---|---|
| `first_bar` | first bar of the finding, counted from 1 | the fact has no bars; its section decides, as before |
| `last_bar` | last bar, included | the same as `first_bar` |
| `track` | the track, for a finding about one track | the track is not judged |
| `section` | the section the finding starts in; for display and for facts without bars | no section |

## A sentence without a place

With the word "track" and a value, or above or below the median: `not_checkable`, `track_without_place`. Without the word "track": compared with the value of the whole song, as before.

## Choice for one sentence with a place

1. Take the located facts of the sentence's measure. None: `unsupported`, `no_fact`.
2. Keep those at the place: equal bars; for a named section all bars inside a section of that name; for a known track the same track.
3. None at the place, no value in the sentence: `contradicted`, `locator`, shown with the first fact of the measure.
   None at the place, the value belongs to a fact of the measure elsewhere: `contradicted`, `locator`, shown with that fact.
   None at the place, the value belongs to no fact of the measure, or the song has no section of that name: `unsupported`, `no_finding_at_place`, without a fact.
4. One whose value fits, or no value in the sentence: `supported`.
5. Else: `contradicted`, `number`, shown with the first fact at the place.
