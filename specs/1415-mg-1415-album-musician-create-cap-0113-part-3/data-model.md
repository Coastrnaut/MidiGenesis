# Data model: MG-1415

## mg.album.motif_order_links/1
- schema, seed
- album: {order [track ids]}
- shuffled: {order [track ids]} or null with note "no other order (one track)"
- motifs[]: {name, status, album: {pairs [{from, to, linked}], linked}, shuffled: {pairs, linked} or null}
