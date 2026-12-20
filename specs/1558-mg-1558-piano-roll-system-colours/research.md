# Research: Piano roll in the system high-contrast colours

## Which system colours

- Decision: window (COLOR_WINDOW), window text (COLOR_WINDOWTEXT), highlight (COLOR_HIGHLIGHT) and highlighted text
  (COLOR_HIGHLIGHTTEXT), read with `GetSysColor` while `SPI_GETHIGHCONTRAST` reports the theme on.
- Rationale: these are the pairs Windows high-contrast themes define for content surfaces and selection; the studio
  already reads the high-contrast flag in the same place.
- Alternatives: the Qt application palette (rejected: the studio replaces it with token colours, MG-533); the
  `QStyleHints` contrast API (rejected: not on every supported Qt 6 version, and it gives no colours).

## Cursor colour

- Decision: the play cursor uses the highlight colour, as it uses the selection colour today.
- Rationale: one colour less to invent; Windows has no cursor pair.

## Beat lines

- Decision: window-text colour, dashed as now.
- Alternatives: COLOR_GRAYTEXT (rejected: high-contrast themes may set it to a low-contrast value).

## Tests on a machine without the system theme

- Decision: when the main window's system-theme probe is set (tests), the system pairs come only from a second probe;
  without it no pairs are used, so existing theme tests keep their token expectations.
