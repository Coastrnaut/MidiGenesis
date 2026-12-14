# Contract: channel plan (MG-3582)

`planChannels(song, options)` -> plan or error.

| Song | maxPorts | Result |
|---|---|---|
| drums + 15 melodic, distinct document channels | 1 | every lane on its document channel, port 1, no shares |
| 30 melodic, all different instruments | 2 | 15 per port, channel 10 unused, no shares |
| 32 melodic, all different | 2 | `export.channels.needs_ports`: `the lanes need 3 ports (or files) to keep their sound apart; 2 are allowed; first lane that did not fit: '<name>' (id <n>)` |
| 32 melodic, all different | 3 | 15, 15, 2 |
| 17 melodic, lanes 16/17 copies of 1/2 (same instrument, no controllers, no same-key overlap) | 1 | lane 16 shares lane 1's channel, lane 17 lane 2's; two share lines |
| same, lane 16 with a bend | 1 | needs 2 ports |
| a document channel 16 | any | `export.channels.invalid` |
| replay on, lanes with source routes | enough | each replayed lane exactly on its route |

`portSongs(song, plan)` -> one song per port: that port's lanes only, in song order, channel = planned; nothing else changed.

Song JSON: `"source": {"port": 0, "channel": 3}` on a track only when set; absent otherwise (unchanged bytes).
