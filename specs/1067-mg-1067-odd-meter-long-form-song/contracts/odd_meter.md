# Contract: odd meter and long form (MG-1067)

| Input | Effect | Errors |
|---|---|---|
| source meter change inside 8 bars | refused | song_from_source.bad_source |
| targetMeter != source meter | refused | song_from_source.meter_conversion_unsupported |
| x/8 source, Drums generated | MG-1065 additive unit per bar | song_from_source.bad_groups (groups not summing to the numerator); role engine + report note for other x/8 without groups |
| pickupTicks / pickupPolicy | repeat or into_next placement | song_from_source.bad_pickup |
| cancel token set | no composition | song_from_source.cancelled |
| deadline passed | no composition | song_from_source.timeout |
| notes > maxNotes | no composition | song_from_source.too_large |
