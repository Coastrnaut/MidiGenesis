# Contract: score marks and the controllers item (MG-3917)

## Score text (inside a part's measure, before the note or rest at the mark's place)

| Mark | XML |
|------|-----|
| crescendo start | `<direction placement="below"><direction-type><wedge type="crescendo"/></direction-type></direction>` |
| diminuendo start | `<direction placement="below"><direction-type><wedge type="diminuendo"/></direction-type></direction>` |
| hairpin end | `<direction placement="below"><direction-type><wedge type="stop"/></direction-type></direction>` |
| pedal down | `<direction placement="below"><direction-type><pedal type="start" line="yes"/></direction-type></direction>` |
| pedal up | `<direction placement="below"><direction-type><pedal type="stop" line="yes"/></direction-type></direction>` |
| ritardando | `<direction placement="above"><direction-type><words>rit.</words></direction-type></direction>` (part 1) |
| accelerando | `<direction placement="above"><direction-type><words>accel.</words></direction-type></direction>` (part 1) |

When the mark's tick is not the place where it is written, `<offset sound="yes">ticks</offset>` follows `</direction-type>`, as for
tempo marks.

## Export drop report, `controllers` item of a part

| Not written (n) of all (m) | Item |
|----------------------------|------|
| n == m | `controllers` / `dropped` / "<m> controller events not written" (unchanged) |
| 0 < n < m | `controllers` / `dropped` / "<n> of <m> controller events not written" |
| n == 0 | no item |
