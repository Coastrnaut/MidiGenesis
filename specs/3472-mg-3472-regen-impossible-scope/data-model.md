# Data model: MG-3472

**Entry of a track in the report**: track, name, notes removed, notes added, notes left out because of locks; "changed" is true when notes were removed or added. One entry for each chosen track, in the order of
the request; the line of text at the same place is written from it. The sums of the report are the sums of the entries.

**Refusal**: code `regen.locked`; text: track, first and last bar counted from 1, the locks, "nothing was regenerated", and for several tracks "leave this track out to regenerate the others".

**Result of a variant** (`mg.variant.result/1`): one optional field more, `message`, only for a failed offline variant. Records without it are read as before.

**Order of the refusals**: first an unknown or locked track, then an engine that cannot be used, then locks that cover all chosen bars. The first one found is told. When several locks cover the bars
together, the text names each of them in the order of time.
