# Contract: refusals of the song workspace

## Locked bars heard differently

Code: the code of the place (plan, D2). Text, after the words the place puts in front:

`the change touches locked material, so nothing was saved. <what to do>: section 'Chorus' (bars 5-8) is locked (its key would change from bar 5).`

`<what to do>` is one of:

- `Unlock it first, change it and lock it again, or leave it out of the change`
- the same with `, or set the old value again where the locked bars begin`, when the change begins before them
- for a compiled plan that would lose controllers: the words of MG-3558

A change of locked notes, chords, controller events or of a locked section's own entry keeps the text and code it had.

Undo, redo and restore are never refused with this text.

## A name that fits several sections

- `section.several`: `"Chorus" is the name of 2 sections: Chorus, bar 5; Chorus, bar 17. Name one of them in this form; nothing was changed`
- `section.none`: `there is no section "Chorus, bar 9"; sections with that name: Chorus, bar 5; Chorus, bar 17` or, without any of that name, `there is no section "Chorus"`
- Two of one name at one bar: `2 sections named "Chorus" begin at bar 5; rename one of them first`

A place shows at most 8 sections and then "and N more".
