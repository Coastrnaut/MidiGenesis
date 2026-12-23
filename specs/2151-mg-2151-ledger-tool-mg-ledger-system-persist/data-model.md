# Data Model: MG-2151

Reference: id (unique, non-empty), kind (dataset | paper | soundfont | library | other), title (non-empty), labels (at least one).
Label: licence (non-empty; "unknown" allowed), origin.
Origin: obtained_from, obtained_on (YYYY-MM-DD, a real date), recorded_by, licence_source; all non-empty; no value contains a forbidden path (out/r6-holdout, holdout-backup, MidiGenesis-out, chart2/lock; case-insensitive).
History: relabel appends; the last label is current; labels are never removed.
