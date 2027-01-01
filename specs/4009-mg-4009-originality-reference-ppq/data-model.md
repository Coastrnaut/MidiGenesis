# Data Model: MG-4009

**Reference**: `ppq` optional, whole number, 1 to 32767; `notesGiven`: the notes came as a list, not from a song file (inside the program only).

**Report, each source**: `ppq` (the grid used) and `ppq_source` = stated | assumed | song.

**Rule**: with a song, its grid; else the stated one; else 480 (assumed). The source is "song" only with a song and
without `notesGiven`; otherwise "stated" with a stated grid and "assumed" without one. A stated grid beside a song must be equal to it.
