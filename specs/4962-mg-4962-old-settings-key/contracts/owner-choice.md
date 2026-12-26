# Contract: the owner's choice about an old key that can't be moved

**Open.** MG-4962 is not joined before the owner has chosen. The code on this branch is choice A.

**The case**: an old settings file holds a usable Claude key as plain text, and the computer's key store can't be read or refuses the key. MG-172
promised: "a key is always erased from the settings file". In every other case that promise stays, and with both choices a stored key is never overwritten.

| | A: the key stays | B: the key is erased |
|---|---|---|
| The settings file | keeps the key until a start at which the store works | holds no key after the start |
| MG-172's promise | broken for this case only | kept |
| What the person can lose | nothing | the key, if this was the only copy. Claude shows a key only once, so a new one has to be made |
| What can leak | whoever can read the person's files, or a backup of them, can read the key, for as long as the store doesn't work. That was already so before the start | nothing new; backups made earlier still hold the key |
| What the person has to do | make the store work and start again, or save a key in the panel | enter the key again, or make a new one, once the store works |
| Several usable keys in the file | all stay; later the first is moved and the others are erased | all are erased |
| Work still to do | none, apart from the build and the tests | change the code, the tests, the plants, this spec and the privacy guide |

## What the Models panel says

**A**: `A Claude key from older settings is still in the settings file as plain text, because the key store could not take it. Make the key store work again
(for example, unlock it) and start MidiGenesis again, or save a key here. The next start then removes it from the file.`

**B**: `A Claude key from older settings was removed from the settings file, but the key store could not take it, so MidiGenesis no longer has it. Make the key
store work again (for example, unlock it), then enter the key here again. If you don't have it any more, make a new one in the Claude Console.`
With B this must also be there at later starts until a key is saved: the file no longer shows that a key was lost, so a mark without any part of the key is kept.

## Recommendation

A. A locked store is usually a passing fault, and A undoes itself at the next good start; a key erased by B can't be brought back.
