# Research: MG-5019

## R1: Where the loss is

- Finding (read, src/gui/mainwindow.cpp): `textsOnlyHere` returned nothing when no song was attached, so neither the close nor the sign-out kept or
  asked anything. The question about unsaved changes looks at the notes only.

## R2: The folder

- Decision: `unsaved-texts` in the folder of the recovery copy (the studio's application data).
- Rationale: it always exists for this user, it isn't synchronised, and `kept-edits` of MG-4370 already uses the same place as its second choice.
- Alternatives considered: the Documents folder (visible, but often synchronised with a cloud, and nobody was asked); a file dialog at the close
  (a sign-out can't show one).

## R3: The next start after a sign-out

- Decision: the paths are remembered in the settings, said once in the status bar and the notice list, and removed.
- Rationale: at a sign-out nobody reads a message, and no song folder leads to the file.
- Alternatives considered: naming every file in the folder at every start (says the same again and again).

## R4: An old project file

- Finding (read, `StudioDocument::planStatus`): `.mgproj` holds a plan that was compiled into the piece, and nothing else that was typed.
- Decision: such a plan in a saved project isn't kept again; every other typed text is.
