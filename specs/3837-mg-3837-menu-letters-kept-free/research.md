# Research: MG-3837

## R1. Why the menu does not open

Qt keeps one table of shortcuts. When two enabled, visible owners have the same key, the key is ambiguous: the owners get it in turn and a
button or label does not act on an ambiguous key, so the first press seems to do nothing. The menu bar loses in the same way.

## R2. One rule or several hundred edits

**Decision**: remove the letter in one place, `FocusNavigator`, which already filters events of every widget of the window.
**Rationale**: about 560 texts carry a letter, most panels exist both in the window and in tests or dialogs of their own, and a new
panel would bring the fault back. The letters come from the menu bar at run time.
**Alternatives considered**: editing the texts (large, and unsafe for later texts); letting the menu bar win at key time without
changing the text (the underline would still promise a key that does something else); a repository check on texts (cannot know which
panel is in which window).

## R3. When the rule runs

**Decision**: when a control is first shown, and on the event that Qt sends to the focused control before it looks a shortcut up
(Alt with a menu letter only). The second one catches texts that were set later.

## R4. Controls with a letter

Buttons, check boxes and radio buttons (own text), labels with a field, group box titles, tab titles. A label without a field shows
`&` as it is and has no key. Setting a button's text also sets its shortcut, so a shortcut that was set apart from the text is put back.

## R5. Panel shortcuts

Of the explicit Alt shortcuts of panels (`grep` over `src/gui`) only Alt+G of the candidate browser is a menu letter (Generate). It
counts while the panel has the focus. New key: Alt+D.
