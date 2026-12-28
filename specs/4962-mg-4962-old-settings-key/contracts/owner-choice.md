# Contract: the owner's choice about an old key that can't be moved

**Answered: choice A, the key stays.** The question was: "May the old plain-text Claude key stay in the settings file, with a notice, until it can be moved?" The owner typed "Yes, keep it" in
the lead session on 2026-12-27 at 23:39 EST (decision 471), after seeing the comparison below and both notices of choice A in full.

- **The yes covers**: choice A, its two notices in the Models panel, and the sentences of `docs/guides/privacy-security.md` that describe the same behaviour.
- **It doesn't cover**: other new words that come with the same branch (MG-4683, MG-4756, MG-4823, MG-4855, MG-4882), planted faults, or the text of B.

The code is choice A. B is kept below as the choice that was not taken.

**The case**: an old settings file holds a usable Claude key as plain text, and the computer's key store can't be read, refuses the key, or holds something that isn't a usable key. MG-172
promised: "a key is always erased from the settings file". In every other case that promise stays, and with both choices nothing stored is ever overwritten.

| | A: the key stays | B: the key is erased |
|---|---|---|
| The settings file | keeps the key until a start at which the store takes it or holds a usable key. If that never happens, it stays for good, unless the person removes the line | holds no key after the start |
| MG-172's promise | broken for this case only | kept |
| What the person can lose | nothing while the key stays. With several usable keys in the file, only the first is moved later; the others are erased then, and all of them if a usable key is stored by then | the key, if this was the only copy. Claude shows a key only once, so a new one has to be made |
| What can leak | whoever can read the person's files, or a backup of them, can read the key, for as long as it stays in the file. Every backup made in that time holds the key too, and still holds it after the key has left the file. That was already so before the start | nothing new; backups made earlier still hold the key |
| What the person has to do | make the store work and start again, or save a key in the panel; when the stored value isn't a usable key, save a key or remove that value | enter the key again, or make a new one, once the store works |
| Several usable keys in the file | all stay; later the first is moved and the others are erased | all are erased |
| Work still to do | none, apart from the build and the tests | change the code, the tests, the plants, this spec and the privacy guide |

## What the Models panel says

**A**: `A Claude key from older settings is still in the settings file as plain text, because the key store could not take it. Make the key store work again
(for example, unlock it) and start MidiGenesis again, or save a key here. The next start then removes it from the file.`

When the store holds something that isn't a usable key, A says: `A Claude key from older settings is still in the settings file as plain text, because the stored
value was not overwritten. Save a key here, or remove the stored value, and start MidiGenesis again. That start then removes it from the file.`

**B**: `A Claude key from older settings was removed from the settings file, but the key store could not take it, so MidiGenesis no longer has it. Make the key
store work again (for example, unlock it), then enter the key here again. If you don't have it any more, make a new one in the Claude Console.`
If a store is only locked, a good key may still be in it. B's text must then also say: `A key that was stored before is still there.` when that is known, and otherwise
that it can't be checked now.
With B this must also be there at later starts until a key is saved: the file no longer shows that a key was lost, so a mark without any part of the key is kept.

## Recommendation

A. A locked store is usually a passing fault, and A undoes itself at the next good start; a key erased by B can't be brought back.
