# Data model: MG-250 Genre profiles

## GenreProfile

| Field | Type | Rule |
|---|---|---|
| preset | GenrePreset (MG-060) | id unique, snake_case; name unique; 40 <= tempoMin <= tempoDefault <= tempoMax <= 200; key scale exists; form parses (template id or `label:bars` list); grammar in {pop, classical, jazz, trance, ambient, modal}; barsPerChord >= 1; groove exists; roles non-empty, engines registered, instruments known |
| family | string | one of electronic, acoustic, jazz, classical, ambient, experimental, popular |
| meterNumerator / meterDenominator | int | numerator 2..12, denominator 4 or 8 |
| rhythmicFeel | string | non-empty documentation |
| harmonicTendency | string | non-empty documentation |
| sources | string | register ids and/or "general practice convention" |
| historical | bool | true for the 10 MG-060 presets only |

Order: historical (MG-060 order) then new. Identity: `preset.id`.

## Descriptor (12 strings)

family; "n/d"; tempo band floor(default/20); groove name + "@" + amount rounded to 0.25; grammar; key scale;
barsPerChord; form signature "sections x total bars"; sorted role names joined by "+"; drum engine or "none"; bass
engine or "none"; melodic engine (Lead role engine, else first non-drum non-bass role engine).

Distinctness rule: Hamming(descriptor a, descriptor b) >= 4 for every pair involving a new profile; historical-only pairs are reported, with the pinned exception classical~piano_solo (3).
