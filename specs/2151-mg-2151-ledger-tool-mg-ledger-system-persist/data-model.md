# Data Model: MG-2151

Reference: id (unique, non-empty), kind (dataset | paper | soundfont | library | other), title (non-empty), labels (at least one).
Label: licence (non-empty; "unknown" allowed), origin.
Origin: obtained_from, obtained_how, obtained_on (YYYY-MM-DD, a real date), recorded_by, licence_source; all non-empty after removing spaces, tabs and line ends. Or exactly `{"state": "unrecorded"}` (written only by the import of MG-1730).
All values: none contains "holdout", "MidiGenesis-out" or "chart2/lock" (backslashes read as slashes, any letter case) or an e-mail address; recorded_by holds no phone number.
History: relabel appends; the last label is current; labels are never removed.
