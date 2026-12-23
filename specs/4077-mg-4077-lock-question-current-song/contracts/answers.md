# Contract: answers to the question about locked material

- The question opens only when tempo, metre or key differ and reach something locked. When the region locks cannot be read, the change is refused at
  once by the rule of MG-3931 and no question opens.
- `doc.lock_warning.cancelled`: "Cancelled: the change would reach locked material; nothing changed."
- `doc.lock_warning.song_changed`: "Not changed: another song or version was opened while you were asked. Look at it and make the change again if you
  still want it."
- After either, the song shown, its versions, its undo steps and its unsaved mark are as before the answer.
