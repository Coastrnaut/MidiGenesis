# Data model: MG-4777

No stored format changes.

| Thing | Key | Written by a delivery | Put back when |
|---|---|---|---|
| Print store | song number | the print of the delivered attempt | the number is missing |
| Index | path of the MIDI file | one row, columns by name | no row has exactly this path in the path column |
| Delivered event | attempt | after print and row | no such event for this attempt, and a delivery record names the attempt and the MIDI |

`DeliverResult.putBack`: any of `print`, `index row`, `delivered event`, in this order; only with state `unchanged`.
