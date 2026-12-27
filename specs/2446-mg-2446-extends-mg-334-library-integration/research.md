# Research: MG-2446

## R1 What MG-334 already does
- Decision: keep `recordOpened` as is: it finds the entry by identity and sets the new path, clears other locations,
  marks it found and stamps the opening, so a moved song keeps one entry. The test proves it for the moved case.
- Rationale: the residual of the ask is the wrong-folder answer and the proof for a folder outside the recent list.

## R2 How to tell a song folder
- Decision: a folder is a song folder when its marker file (`workspace.sqlite`) is a regular file in it.
- Rationale: the same rule `library rebuild` uses (scanRoot); no song is opened by the check.

## R3 Inside a song
- Decision: walk up to 8 parents looking for the marker; report the nearest one's folder name.
- Alternatives: open the parent automatically (rejected, clarification Q1).

## R4 Importable files
- Decision: count regular files directly in the folder whose extension `legacyFormatForPath` recognises
  (.mgproj, .mid, .midi, .mgl, .json, .txt). A plain .txt or .json may be counted; the sentence says "may be imported".
- Alternatives: parse each file (too slow, and reads content).

## R5 Exit codes
- Decision: missing -> ws.cli.not_found-class exit 3; others exit 7 (clarification Q2).
