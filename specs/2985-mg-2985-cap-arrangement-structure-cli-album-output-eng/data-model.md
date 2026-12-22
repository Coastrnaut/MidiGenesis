# Data model: MG-2985

- **Controls row**: "id|title|key|tempo|slot|energy" text per track, in track_list order.
- **Expected change**: rows i with (i-1) mod n == k-1 differ only in key, which becomes the new key k; all other rows equal.
