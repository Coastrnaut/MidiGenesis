# Contract: `studio album motif-map --order-links` (MG-1415)

`studio album motif-map --project DIR [--album TOKEN] [--order-links] [--seed N] [--json]`.
Without `--order-links` the result is byte-identical to MG-703's. With it, `result.order_links` is the
mg.album.motif_order_links/1 document of data-model.md. A pair is linked when both songs are measured and carry a whole
use (type not fragmented) of the motif. Read-only, offline, deterministic for a seed (default 20261203).
