# Data model: palette target text

`paletteTargetText(entry)` = "<label> (<menu path>), keys <keys>|no keys: <target>[; unavailable: <reason>]" where
target is "runs the command <id>" (Command), "opens the panel <catalogueId>" (Panel) or "opens the setting <section>
(<catalogueId>)" (Setting). The GUI shows "Selected: " + that text after the result count.
