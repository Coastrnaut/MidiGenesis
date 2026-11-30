# Data model: MG-312 tokens.json (schema 1)

| Key | Content | Rules |
|---|---|---|
| typography | family, ramp {name: {size, line, weight}} | size ≥ 12; weights 400/600 |
| spacing | {name: px} | multiples of 4 |
| sizes | control, controlMin, icon, focusRing, trackHeaderMin | controlMin ≥ 24 |
| motion | {name: {ms, reducedMs}} | reducedMs = 0 |
| themes | {light, dark, high-contrast: {colors: {token: "#RRGGBB"}}} | identical token sets |
| pairs | [{fg, bg, kind: text/large-text/ui/exempt, use}] | every fg/bg token exists; checked in every theme |
| trackPalette | {light: [12], dark: [12], highContrast: "dark"}, canvas tokens, patterns[4], rule | contrast ≥ 3 vs canvases, min ΔE ≥ 15 |
| status | {id: {label, icon, color}} | 10 ids; color is a token paired as text on window |
| icons | {name: {file, meaning}} | file exists and passes icon rules |
| qt | {theme mapping role -> token} | role names from QPalette |
| windowsHighContrast | {token: SystemColor name} | for every high-contrast colour token |
