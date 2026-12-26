# Contract: the words about a mark

> a mark for the score and for instruments with key switches; it doesn't change length or velocity. For a short note write a shorter LENGTH, for an accent a higher VELOCITY.

| Place | Before | After |
|---|---|---|
| coverage page, `articulation.staccato` | Detached, shortened note. | Staccato, + the words |
| `articulation.legato` | Connected to the next note. | Legato, + the words |
| `articulation.accent` | Emphasized attack. | Accent, + the words |
| `articulation.tenuto` | Held for its full value. | Tenuto, + the words |
| `articulation.marcato` | Strongly accented. | Marcato, + the words |
| `articulation.normal` | Default articulation. | No mark. |
| `patch_op.articulation` | Sets the articulation of every unlocked note in the region. | Marks every unlocked note in the region: + the words |
| grammar files, `articulation` | Note articulation. | NORMAL is no mark; the others are + the words |
| grammar page, PATCH | (nothing) | the five marks are each + the words, and compile says so in one note |
| compile | (nothing) | note `mgl.compile.mark_only`: ARTICULATION STACCATO is + the words |
