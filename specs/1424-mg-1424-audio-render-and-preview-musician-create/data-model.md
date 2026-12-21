# Data model: tuning

**Plan** (`tuning`): `name` (word of 1 to 32 letters, digits, underscores, lower case inside) and `cents` (numbers).

| Rule | Diagnostic |
|---|---|
| name length and characters | `mgl.sem.bad_tuning_name` |
| as many entries as the scale in use has degrees, or 12 | `mgl.sem.tuning_length` |
| first entry 0; each larger than the one before; below 1200; at most 200 from the degree's ordinary place | `mgl.sem.tuning_value` at the entry |
| fits into 15 melodic channels | `mgl.compile.tuning_channels` |

Remarks: `mgl.compile.tuning_export_only` (the built-in sound plays the ordinary tuning) and, as a warning,
`mgl.compile.tuning_between` (how many notes lie between two degrees).

**Song record** (metadata `mgl.tuning`): `<name> <s0> ... <s11>`, the shift in cents of pitch class C to B, each a decimal
with at most 6 digits after the point and a point in every locale. A record that cannot be read is treated as no tuning
and reported by the export; compiling never writes such a record.

**Derivation**: with tonic pitch class T and degree steps d(i) of the scale, the shift of T + d(i) is cents(i) - 100 d(i).
A pitch class between d(i) and d(i+1) (the last neighbour being 1200) takes the linear value between them.

**Channel use of a part**: channel, bend, end of its last note, keys that sound. A part starts on its own channel when no
earlier tuned part has taken it.
