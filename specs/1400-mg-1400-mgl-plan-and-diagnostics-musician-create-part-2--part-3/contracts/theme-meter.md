# Contract: `METER` in a THEME (MG-1400)

Text: `THEME HOOK { METER 4/4; MOTIF ...; RHYTHM ... }`, once per theme, first in canonical order.
JSON: `"meter": {"numerator": 4, "denominator": 4}` in `themes[*]`.

Values: the same range and the same error as the top-level `METER`.

Example in 3/4: `RHYTHM 1/4 1/4 1/4 1/4` plays 1/4 1/4 1/8 1/8; `RHYTHM 1/2 1/2` plays 1/2 1/4.

Fit of one bar that is too long, repeated until it fits: take the longest item, the last of equal ones; take away the
excess if at least half of the item remains, else half of it. A bar that is too short gets a longer last item.
