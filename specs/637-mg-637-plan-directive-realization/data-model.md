# Data model: Plan directive realization (MG-637)

No persisted entities. Derived values only.

| Entity | Fields | Rules |
|---|---|---|
| No-effect diagnostic | code `mgl.compile.no_effect`, severity Warning, path (`/sections/i/energy_to`, `/tracks/i/variation`, `/tracks/i/overrides/k/variation`, `/themes/i/development`, `/harmonies/i/voicing`, `/harmonies/i/cadences`), location, message, hint | one per directive occurrence that cannot act; deterministic order (plan order) |
| Lint finding | rule `lint.directive.no_effect`, severity Warning, same path/location/message/hint | mirrors the diagnostic |
| ThemeItem | optional pitch, length in ticks | developed per statement; never stored |
| Realized note | velocity (ramp/drum variation), pitch (variation/development) | 1..127 velocity, 0..127 pitch, inside the section |

State: plan text -> (validate) diagnostics -> (compile) score. Plans and projects keep their format; compile output is committed by the workspace as before.
