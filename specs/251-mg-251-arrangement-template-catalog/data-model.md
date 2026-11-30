# Data model: MG-251 Arrangement templates

## ArrangementTemplate

| Field | Rule |
|---|---|
| id | `[a-z0-9_]+`, unique in the form-name namespace |
| name, family, description, sources | non-empty; family in {song, dance, jazz, classical, score, ambient, folk, experimental} (historical: "historical") |
| aliases | >= 1 for new templates; `[a-z0-9_]+`; unique across ids, aliases and historical names |
| meterNumerator / meterDenominator | numerator 2..15; denominator 4 or 8 |
| tempo | nominal quarter-note BPM, 40..200 (the song engine limit) |
| minMinutes, maxMinutes | 1 <= min <= max <= 20 (new templates) |
| sections | 1..64 sections; total bars <= 2048 |
| historical | true for the 8 MG-060 templates only |

## TemplateSection

| Field | Rule |
|---|---|
| label | `[a-z0-9_]+`, unique within the template |
| type | label without trailing digits |
| bars | 1..2048 |
| energy | 0..1 |
| roles | >= 1 role letters D B K C P S A G L W R X (historical: empty = all roles) |

## Derived

beats = bars_total x num x 4 / den; minutes = beats / tempo. Distance per spec US3/AC2.
