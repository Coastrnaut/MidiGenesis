# Research: The Brief panel follows the branch and the song in front

## R1. Where the fault comes from

- **Found**: the panel loads the document's brief when it is built. The studio builds its panels before a song is opened, and the panel's load does
  nothing without a song. After opening, nobody asks it again; after a switch only a read-only window does (MG-4767). A load without a stored brief
  leaves the fields as they are. Every edit then stores the whole brief under the branch in front.
- **Decision**: ask the panel after every opening and every switch, and empty it when there is no brief.
- **Alternative**: the panel listens to the document's "changed" signal. Rejected: that signal also comes after every note edit, and the window has to
  look at the typed text before the panel changes.

## R2. How to tell typed text from shown text

- **Decision**: the panel remembers its text right after loading. Text differs from it only when somebody typed or chose a template. If the document's
  draft equals the text, the song has it; otherwise it stands only in the window.
- **Alternative**: compare with the stored text alone. Rejected: an old brief in another layout would count as typed.

## R3. Where a text goes that would be lost

- **Decision**: the new file in the song folder that MG-4767 uses, with a name that says why. In a song that is open read-only, too: the file is new
  and the song's data isn't touched.
- **Alternatives**: a question before the switch (stops the person each time, though nothing need be lost); joining the texts (changes a brief that is
  later sent to a model).

## R4. A switch when a text can't be kept anywhere

- **Decision**: refuse the switch and say why. The text stays in front of the person.

## R5. An unreadable stored brief

- **Decision**: leave it stored, show empty fields and the reason, and copy it into a file at the first edit, which is the moment it would be replaced.
- **Alternative**: copy it on every load. Rejected: a new file for each switch.

## R6. New song

- **Found**: New song first opens the folder and then stores the brief given in its own panel. A brief typed in the Brief tab before would become the
  song's for a moment and then be replaced.
- **Decision**: when New song has finished, the window compares again, as after opening.

## R7. The other panels that hold typed text (FR-009)

| Panel | Where its text belongs | Same fault? |
|---|---|---|
| Plan text editor | one per branch | Switch: no (MG-1638). Opening: yes, a text typed before was replaced without a word. Repaired here. |
| Composer session, answers, resume record | one per branch, tied to the branch it was read from (MG-382) | No |
| Track last shown | one per branch, not typed | No |
| Plan editor form | an unsaved form with its own branch field; stored only by its Save button | No: a switch neither changes nor stores it |
| Region instruction, AI verbs, kept candidates | always the main branch, stored only by their button | No text is lost, but they write to main while another branch is in front. Reported to the lead as a separate fault. |
| Notes on candidates | the candidate chosen in the list | No: it isn't tied to a branch |
| Quick compose, New composition, New song, factory pages | a new song, or the per-user settings | No |
| Templates, History | nothing of their own; they fill the Brief panel at the person's request | No |

## R8. Closing the window

- **Found**: closing stores the drafts, but not one that the song refused, and nothing typed in a read-only song. Nobody was told.
- **Decision**: the file of R3 and a message before the window closes. A message, because the status line goes with the window. When no file can be
  written, a question, as for edits that can't be saved.
- **Alternative**: always ask. Rejected: with a file nothing is lost, so there is nothing to decide. When Windows ends the session nobody is asked.

## R9. Values that a field can't show

- **Found**: the panel read all fields back at each edit, so a tempo was stored with one decimal, a duration in whole seconds, and a style that
  isn't in the list as none.
- **Decision**: the panel keeps the loaded brief and replaces only the fields that the person changed. An unknown style or tuning gets an entry in
  the list until the next load.
- **Alternative**: more decimals in the fields. Rejected: it moves the limit and does nothing for the lists.
