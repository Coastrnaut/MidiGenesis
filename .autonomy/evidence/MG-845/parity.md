# MG-845 (R6-269) parity record

Old: the Python check (`python -I scripts/<file> ...`). New: `mg_repo_check <subcommand> --root DIR <op> ...`. The old scripts run with `-X utf8` so that both sides print UTF-8 (on a Windows pipe Python would otherwise print the em dash of the wireframe label in the ANSI code page; the CTest pass expressions match ASCII only). Planted trees are rebuilt at the same path for each side; defect lines are compared sorted. `<tmp>` stands for the temporary folder, `<root>` for the repository root, `<build>` for the build folder. Produced by `python -I .autonomy/evidence/MG-845/parity_run.py <root> <build>/Release <Qt bin>`.

## design-tokens (replaces scripts/design_tokens.py, tests/scripts/test_design_tokens.py, tests/scripts/pianoroll_palette_oracle.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| baseline_passes | 0 | 0 | 0 | 0 | yes |
| low_contrast_text | 1 | 1 | 3 | 3 | yes |
| low_contrast_ui | 1 | 1 | 2 | 2 | yes |
| high_contrast_text_needs_seven | 1 | 1 | 2 | 2 | yes |
| missing_token_in_one_theme | 1 | 1 | 1 | 1 | yes |
| pair_unknown_token | 1 | 1 | 1 | 1 | yes |
| palette_low_contrast | 1 | 1 | 2 | 2 | yes |
| palette_cvd_collision | 1 | 1 | 4 | 4 | yes |
| palette_length | 1 | 1 | 1 | 1 | yes |
| status_without_icon | 1 | 1 | 1 | 1 | yes |
| status_label_not_glossary | 1 | 1 | 1 | 1 | yes |
| icon_raster | 1 | 1 | 1 | 1 | yes |
| icon_external_href | 1 | 1 | 2 | 2 | yes |
| icon_fixed_colour | 1 | 1 | 1 | 1 | yes |
| icon_missing_file | 1 | 1 | 1 | 1 | yes |
| font_too_small | 1 | 1 | 1 | 1 | yes |
| spacing_grid | 1 | 1 | 1 | 1 | yes |
| control_min | 1 | 1 | 1 | 1 | yes |
| motion_reduced | 1 | 1 | 1 | 1 | yes |
| unknown_qt_role | 1 | 1 | 1 | 1 | yes |
| missing_windows_mapping | 1 | 1 | 1 | 1 | yes |
| focus_pair_required | 1 | 1 | 2 | 2 | yes |
| stale_table | 1 | 1 | 1 | 1 | yes |
| malformed_tokens_json | 2 | 2 | 1 | 1 | yes |
| oracle-current-tree | 0 | 0 | 0 | 0 | yes |
| oracle-real_dump | 0 | 0 | 0 | 0 | yes |
| oracle-contrast_value_off | 1 | 1 | 1 | 1 | yes |
| oracle-palette_colour_differs | 1 | 1 | 1 | 1 | yes |
| oracle-track_style_label_differs | 1 | 1 | 1 | 1 | yes |
| oracle-worst_pair_index_differs | 1 | 1 | 1 | 1 | yes |
| oracle-many_mismatches_first_20_listed | 1 | 1 | 20 | 20 | yes |
| oracle-dump_exit_3 | 1 | 1 | 1 | 1 | yes |

### design-tokens / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 0 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 0 defects`

### design-tokens / baseline_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 0 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 0 defects`

### design-tokens / low_contrast_text

Old defect lines:
```text
ERROR contrast light textSecondary/base: 2.154 < 4.5 (text)
ERROR contrast light textSecondary/surface: 2.154 < 4.5 (text)
ERROR contrast light textSecondary/window: 2.012 < 4.5 (text)
```
New defect lines:
```text
ERROR contrast light textSecondary/base: 2.154 < 4.5 (text)
ERROR contrast light textSecondary/surface: 2.154 < 4.5 (text)
ERROR contrast light textSecondary/window: 2.012 < 4.5 (text)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 2.01, palette min dE 16.2, 3 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 2.01, palette min dE 16.2, 3 defects`

### design-tokens / low_contrast_ui

Old defect lines:
```text
ERROR contrast dark border/base: 1.335 < 3.0 (ui)
ERROR contrast dark border/window: 1.475 < 3.0 (ui)
```
New defect lines:
```text
ERROR contrast dark border/base: 1.335 < 3.0 (ui)
ERROR contrast dark border/window: 1.475 < 3.0 (ui)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 1.34, palette min dE 16.2, 2 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 1.34, palette min dE 16.2, 2 defects`

### design-tokens / high_contrast_text_needs_seven

Old defect lines:
```text
ERROR contrast high-contrast link/base: 5.034 < 7.0 (text)
ERROR contrast high-contrast link/window: 5.034 < 7.0 (text)
```
New defect lines:
```text
ERROR contrast high-contrast link/base: 5.034 < 7.0 (text)
ERROR contrast high-contrast link/window: 5.034 < 7.0 (text)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 2 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 2 defects`

### design-tokens / missing_token_in_one_theme

Old defect lines:
```text
ERROR theme dark: token 'statusDraft' not defined in every theme
```
New defect lines:
```text
ERROR theme dark: token 'statusDraft' not defined in every theme
```
Old last line: `design tokens: 3 themes, 0 pairs checked, min ratio 0.00, palette min dE 0.0, 1 defects`  
New last line: `design tokens: 3 themes, 0 pairs checked, min ratio 0.00, palette min dE 0.0, 1 defects`

### design-tokens / pair_unknown_token

Old defect lines:
```text
ERROR schema pair nope/window: unknown token
```
New defect lines:
```text
ERROR schema pair nope/window: unknown token
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / palette_low_contrast

Old defect lines:
```text
ERROR palette light[3] #E8E8F0 on light.canvas: 1.219 < 3.0
ERROR palette light[3] #E8E8F0 on light.canvasAlt: 1.138 < 3.0
```
New defect lines:
```text
ERROR palette light[3] #E8E8F0 on light.canvas: 1.219 < 3.0
ERROR palette light[3] #E8E8F0 on light.canvasAlt: 1.138 < 3.0
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 17.5, 2 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 17.5, 2 defects`

### design-tokens / palette_cvd_collision

Old defect lines:
```text
ERROR cvd dark deutan: colours 4 and 5 differ by dE 0.0 < 15.0
ERROR cvd dark normal: colours 4 and 5 differ by dE 0.0 < 15.0
ERROR cvd dark protan: colours 4 and 5 differ by dE 0.0 < 15.0
ERROR cvd dark tritan: colours 4 and 5 differ by dE 0.0 < 15.0
```
New defect lines:
```text
ERROR cvd dark deutan: colours 4 and 5 differ by dE 0.0 < 15.0
ERROR cvd dark normal: colours 4 and 5 differ by dE 0.0 < 15.0
ERROR cvd dark protan: colours 4 and 5 differ by dE 0.0 < 15.0
ERROR cvd dark tritan: colours 4 and 5 differ by dE 0.0 < 15.0
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 0.0, 4 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 0.0, 4 defects`

### design-tokens / palette_length

Old defect lines:
```text
ERROR palette light: 11 colours, 12 required
```
New defect lines:
```text
ERROR palette light: 11 colours, 12 required
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.6, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.6, 1 defects`

### design-tokens / status_without_icon

Old defect lines:
```text
ERROR status saved: icon 'missing-icon' not in icon inventory
```
New defect lines:
```text
ERROR status saved: icon 'missing-icon' not in icon inventory
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / status_label_not_glossary

Old defect lines:
```text
ERROR status saved: label 'Synced' must be 'Saved' (MG-310 glossary)
```
New defect lines:
```text
ERROR status saved: label 'Synced' must be 'Saved' (MG-310 glossary)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / icon_raster

Old defect lines:
```text
ERROR icon play.svg: element <image> not allowed (original paths only)
```
New defect lines:
```text
ERROR icon play.svg: element <image> not allowed (original paths only)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / icon_external_href

Old defect lines:
```text
ERROR icon stop.svg: element <use> not allowed (original paths only)
ERROR icon stop.svg: external reference 'https://example.invalid/a.svg#x'
```
New defect lines:
```text
ERROR icon stop.svg: element <use> not allowed (original paths only)
ERROR icon stop.svg: external reference 'https://example.invalid/a.svg#x'
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 2 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 2 defects`

### design-tokens / icon_fixed_colour

Old defect lines:
```text
ERROR icon lock.svg: stroke='#FF0000' (only currentColor or none)
```
New defect lines:
```text
ERROR icon lock.svg: stroke='#FF0000' (only currentColor or none)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / icon_missing_file

Old defect lines:
```text
ERROR icon loop: file loop.svg missing
```
New defect lines:
```text
ERROR icon loop: file loop.svg missing
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / font_too_small

Old defect lines:
```text
ERROR type caption: size 10 below 12 px
```
New defect lines:
```text
ERROR type caption: size 10 below 12 px
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / spacing_grid

Old defect lines:
```text
ERROR spacing sm: 6 is not a multiple of 4
```
New defect lines:
```text
ERROR spacing sm: 6 is not a multiple of 4
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / control_min

Old defect lines:
```text
ERROR size controlMin: 20 below 24 px
```
New defect lines:
```text
ERROR size controlMin: 20 below 24 px
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / motion_reduced

Old defect lines:
```text
ERROR motion panel: reducedMs must be 0
```
New defect lines:
```text
ERROR motion panel: reducedMs must be 0
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / unknown_qt_role

Old defect lines:
```text
ERROR qt Fancy: not a QPalette colour role
```
New defect lines:
```text
ERROR qt Fancy: not a QPalette colour role
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / missing_windows_mapping

Old defect lines:
```text
ERROR qt windowsHighContrast link: no Windows system colour mapping
```
New defect lines:
```text
ERROR qt windowsHighContrast link: no Windows system colour mapping
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / focus_pair_required

Old defect lines:
```text
ERROR contrast focus/base: focus ring pair (ui) must be declared
ERROR contrast focus/window: focus ring pair (ui) must be declared
```
New defect lines:
```text
ERROR contrast focus/base: focus ring pair (ui) must be declared
ERROR contrast focus/window: focus ring pair (ui) must be declared
```
Old last line: `design tokens: 3 themes, 114 pairs checked, min ratio 3.64, palette min dE 16.2, 2 defects`  
New last line: `design tokens: 3 themes, 114 pairs checked, min ratio 3.64, palette min dE 16.2, 2 defects`

### design-tokens / stale_table

Old defect lines:
```text
ERROR stale design-system.md: contrast table differs from the tokens (run report)
```
New defect lines:
```text
ERROR stale design-system.md: contrast table differs from the tokens (run report)
```
Old last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`  
New last line: `design tokens: 3 themes, 123 pairs checked, min ratio 3.64, palette min dE 16.2, 1 defects`

### design-tokens / malformed_tokens_json

Old defect lines:
```text
ERROR cannot read design tokens: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)
```
New defect lines:
```text
ERROR cannot read design tokens: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)
```
Old last line: `ERROR cannot read design tokens: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)`  
New last line: `ERROR cannot read design tokens: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)`

### design-tokens / oracle-current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `palette oracle: 30537 values compared, 0 mismatches`  
New last line: `palette oracle: 30537 values compared, 0 mismatches`

### design-tokens / oracle-real_dump

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `palette oracle: 30537 values compared, 0 mismatches`  
New last line: `palette oracle: 30537 values compared, 0 mismatches`

### design-tokens / oracle-contrast_value_off

Old defect lines:
```text
ERROR light contrast[2][0]: 8.979033902388078 != 8.969033902388079
```
New defect lines:
```text
ERROR light contrast[2][0]: 8.979033902388078 != 8.969033902388079
```
Old last line: `palette oracle: 30537 values compared, 1 mismatches`  
New last line: `palette oracle: 30537 values compared, 1 mismatches`

### design-tokens / oracle-palette_colour_differs

Old defect lines:
```text
ERROR dark colours: ['#000000', '#FF7711', '#FFCCAA', '#AA6677', '#9944FF', '#889955', '#00EEEE', '#AADD66', '#5577AA', '#DD3322', '#EE99AA', '#FF33CC'] != ['#77AAFF', '#FF7711', '#FFCCAA', '#AA6677', '#9944FF', '#889955', '#00EEEE', '#AADD66', '#5577AA', '#DD3322', '#EE99AA', '#FF33CC']
```
New defect lines:
```text
ERROR dark colours: ['#000000', '#FF7711', '#FFCCAA', '#AA6677', '#9944FF', '#889955', '#00EEEE', '#AADD66', '#5577AA', '#DD3322', '#EE99AA', '#FF33CC'] != ['#77AAFF', '#FF7711', '#FFCCAA', '#AA6677', '#9944FF', '#889955', '#00EEEE', '#AADD66', '#5577AA', '#DD3322', '#EE99AA', '#FF33CC']
```
Old last line: `palette oracle: 30537 values compared, 1 mismatches`  
New last line: `palette oracle: 30537 values compared, 1 mismatches`

### design-tokens / oracle-track_style_label_differs

Old defect lines:
```text
ERROR high-contrast style 3: ['#AA6677', 'solid', 'Wrong'] != ['#AA6677', 'solid', '3']
```
New defect lines:
```text
ERROR high-contrast style 3: ['#AA6677', 'solid', 'Wrong'] != ['#AA6677', 'solid', '3']
```
Old last line: `palette oracle: 30537 values compared, 1 mismatches`  
New last line: `palette oracle: 30537 values compared, 1 mismatches`

### design-tokens / oracle-worst_pair_index_differs

Old defect lines:
```text
ERROR light worst pair normal: [4, 11] != [3, 11]
```
New defect lines:
```text
ERROR light worst pair normal: [4, 11] != [3, 11]
```
Old last line: `palette oracle: 30537 values compared, 1 mismatches`  
New last line: `palette oracle: 30537 values compared, 1 mismatches`

### design-tokens / oracle-many_mismatches_first_20_listed

Old defect lines:
```text
ERROR dark contrast[0][0]: 8.589981935904383 != 7.589981935904383
ERROR dark contrast[0][1]: 8.045670793836408 != 7.045670793836407
ERROR dark contrast[1][0]: 7.677442644861201 != 6.677442644861201
ERROR dark contrast[1][1]: 7.198573727542134 != 6.198573727542134
ERROR dark contrast[2][0]: 13.232192080508064 != 12.232192080508064
ERROR dark contrast[2][1]: 12.354967536686688 != 11.354967536686688
ERROR dark contrast[3][0]: 5.12215062780578 != 4.12215062780578
ERROR dark contrast[3][1]: 4.826532991960928 != 3.8265329919609283
ERROR dark contrast[4][0]: 4.910105953630234 != 3.9101059536302345
ERROR dark contrast[4][1]: 4.629694978320888 != 3.6296949783208885
ERROR dark contrast[5][0]: 6.693169687172109 != 5.693169687172109
ERROR dark contrast[5][1]: 6.284887332802818 != 5.284887332802818
ERROR dark contrast[6][0]: 13.227814258674488 != 12.227814258674488
ERROR dark contrast[6][1]: 12.350903667800845 != 11.350903667800845
ERROR dark contrast[7][0]: 12.195808460244002 != 11.195808460244002
ERROR dark contrast[7][1]: 11.392907565244231 != 10.392907565244231
ERROR dark contrast[8][0]: 4.89331299774479 != 3.8933129977447902
ERROR dark contrast[8][1]: 4.614106319504119 != 3.6141063195041188
ERROR dark contrast[9][0]: 4.864244423295547 != 3.8642444232955477
ERROR dark contrast[9][1]: 4.587122380972375 != 3.5871223809723753
```
New defect lines:
```text
ERROR dark contrast[0][0]: 8.589981935904383 != 7.589981935904383
ERROR dark contrast[0][1]: 8.045670793836408 != 7.045670793836407
ERROR dark contrast[1][0]: 7.677442644861201 != 6.677442644861201
ERROR dark contrast[1][1]: 7.198573727542134 != 6.198573727542134
ERROR dark contrast[2][0]: 13.232192080508064 != 12.232192080508064
ERROR dark contrast[2][1]: 12.354967536686688 != 11.354967536686688
ERROR dark contrast[3][0]: 5.12215062780578 != 4.12215062780578
ERROR dark contrast[3][1]: 4.826532991960928 != 3.8265329919609283
ERROR dark contrast[4][0]: 4.910105953630234 != 3.9101059536302345
ERROR dark contrast[4][1]: 4.629694978320888 != 3.6296949783208885
ERROR dark contrast[5][0]: 6.693169687172109 != 5.693169687172109
ERROR dark contrast[5][1]: 6.284887332802818 != 5.284887332802818
ERROR dark contrast[6][0]: 13.227814258674488 != 12.227814258674488
ERROR dark contrast[6][1]: 12.350903667800845 != 11.350903667800845
ERROR dark contrast[7][0]: 12.195808460244002 != 11.195808460244002
ERROR dark contrast[7][1]: 11.392907565244231 != 10.392907565244231
ERROR dark contrast[8][0]: 4.89331299774479 != 3.8933129977447902
ERROR dark contrast[8][1]: 4.614106319504119 != 3.6141063195041188
ERROR dark contrast[9][0]: 4.864244423295547 != 3.8642444232955477
ERROR dark contrast[9][1]: 4.587122380972375 != 3.5871223809723753
```
Old last line: `palette oracle: 30537 values compared, 24 mismatches`  
New last line: `palette oracle: 30537 values compared, 24 mismatches`

### design-tokens / oracle-dump_exit_3

Old defect lines:
```text
ERROR dump exit 3: dump failed
```
New defect lines:
```text
ERROR dump exit 3: dump failed
```
Old last line: `ERROR dump exit 3: dump failed`  
New last line: `ERROR dump exit 3: dump failed`

## ux-wireframes (replaces scripts/ux_wireframes.py, tests/scripts/test_ux_wireframes.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| baseline_passes | 0 | 0 | 0 | 0 | yes |
| missing_file | 1 | 1 | 1 | 1 | yes |
| wrong_size | 1 | 1 | 2 | 2 | yes |
| viewbox_mismatch | 1 | 1 | 2 | 2 | yes |
| missing_title_label | 1 | 1 | 2 | 2 | yes |
| missing_visible_label | 1 | 1 | 2 | 2 | yes |
| missing_header_item | 1 | 1 | 2 | 2 | yes |
| unmatched_callout | 1 | 1 | 2 | 2 | yes |
| unknown_capability | 1 | 1 | 2 | 2 | yes |
| too_few_callouts | 1 | 1 | 8 | 8 | yes |
| font_too_small | 1 | 1 | 2 | 2 | yes |
| coloured_fill | 1 | 1 | 2 | 2 | yes |
| stale_render | 1 | 1 | 1 | 1 | yes |
| recovery_keyword_missing | 1 | 1 | 2 | 2 | yes |
| keyboard_route_missing | 1 | 1 | 2 | 2 | yes |
| responsive_rule_violated | 1 | 1 | 2 | 2 | yes |
| recovery_banner_missing | 1 | 1 | 2 | 2 | yes |
| doc_not_listing_screen | 1 | 1 | 1 | 1 | yes |
| malformed_screens_json | 2 | 2 | 1 | 1 | yes |

### ux-wireframes / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 0 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 0 defects`

### ux-wireframes / baseline_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 0 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 0 defects`

### ux-wireframes / missing_file

Old defect lines:
```text
ERROR missing history-1920x1080.svg
```
New defect lines:
```text
ERROR missing history-1920x1080.svg
```
Old last line: `wireframes: 14 SVGs, 82 annotations, 1 defects`  
New last line: `wireframes: 14 SVGs, 82 annotations, 1 defects`

### ux-wireframes / wrong_size

Old defect lines:
```text
ERROR size compose-1280x720.svg: width/height/viewBox must be 1280x720 and '0 0 1280 720'
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR size compose-1280x720.svg: width/height/viewBox must be 1280x720 and '0 0 1280 720'
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / viewbox_mismatch

Old defect lines:
```text
ERROR size compose-1280x720.svg: width/height/viewBox must be 1280x720 and '0 0 1280 720'
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR size compose-1280x720.svg: width/height/viewBox must be 1280x720 and '0 0 1280 720'
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / missing_title_label

Old defect lines:
```text
ERROR label compose-1280x720.svg: <title> must contain 'Conceptual wireframe — not built UI'
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR label compose-1280x720.svg: <title> must contain 'Conceptual wireframe — not built UI'
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / missing_visible_label

Old defect lines:
```text
ERROR label compose-1280x720.svg: visible text#conceptual-label with 'Conceptual wireframe — not built UI' missing
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR label compose-1280x720.svg: visible text#conceptual-label with 'Conceptual wireframe — not built UI' missing
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / missing_header_item

Old defect lines:
```text
ERROR header compose-1280x720.svg: header item 'save' missing
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR header compose-1280x720.svg: header item 'save' missing
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / unmatched_callout

Old defect lines:
```text
ERROR callout compose-1280x720.svg: callouts [1, 2, 3, 4, 5, 6, 7, 8] and annotations [2, 3, 4, 5, 6, 7, 8, 99] must match and be 1..N
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR callout compose-1280x720.svg: callouts [1, 2, 3, 4, 5, 6, 7, 8] and annotations [2, 3, 4, 5, 6, 7, 8, 99] must match and be 1..N
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / unknown_capability

Old defect lines:
```text
ERROR capability edit-1280x720.svg: annotation 1 references 'actionDoesNotExist' (not in capability map, not new:)
ERROR capability edit-1920x1080.svg: annotation 1 references 'actionDoesNotExist' (not in capability map, not new:)
```
New defect lines:
```text
ERROR capability edit-1280x720.svg: annotation 1 references 'actionDoesNotExist' (not in capability map, not new:)
ERROR capability edit-1920x1080.svg: annotation 1 references 'actionDoesNotExist' (not in capability map, not new:)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / too_few_callouts

Old defect lines:
```text
ERROR callout analyze-1280x720.svg: 3 callouts, at least 5 required
ERROR callout analyze-1920x1080.svg: 3 callouts, at least 5 required
ERROR keyword analyze analyze-1280x720.svg: no annotation on hdr-save
ERROR keyword analyze analyze-1280x720.svg: no annotation on hdr-transport
ERROR keyword analyze analyze-1280x720.svg: no keyboard route (Ctrl+...) annotated
ERROR keyword analyze analyze-1920x1080.svg: no annotation on hdr-save
ERROR keyword analyze analyze-1920x1080.svg: no annotation on hdr-transport
ERROR keyword analyze analyze-1920x1080.svg: no keyboard route (Ctrl+...) annotated
```
New defect lines:
```text
ERROR callout analyze-1280x720.svg: 3 callouts, at least 5 required
ERROR callout analyze-1920x1080.svg: 3 callouts, at least 5 required
ERROR keyword analyze analyze-1280x720.svg: no annotation on hdr-save
ERROR keyword analyze analyze-1280x720.svg: no annotation on hdr-transport
ERROR keyword analyze analyze-1280x720.svg: no keyboard route (Ctrl+...) annotated
ERROR keyword analyze analyze-1920x1080.svg: no annotation on hdr-save
ERROR keyword analyze analyze-1920x1080.svg: no annotation on hdr-transport
ERROR keyword analyze analyze-1920x1080.svg: no keyboard route (Ctrl+...) annotated
```
Old last line: `wireframes: 14 SVGs, 82 annotations, 8 defects`  
New last line: `wireframes: 14 SVGs, 82 annotations, 8 defects`

### ux-wireframes / font_too_small

Old defect lines:
```text
ERROR font compose-1280x720.svg: font-size 9 below 12
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR font compose-1280x720.svg: font-size 9 below 12
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / coloured_fill

Old defect lines:
```text
ERROR colour compose-1280x720.svg: fill #FF0000 is not a neutral grey
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR colour compose-1280x720.svg: fill #FF0000 is not a neutral grey
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / stale_render

Old defect lines:
```text
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 1 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 1 defects`

### ux-wireframes / recovery_keyword_missing

Old defect lines:
```text
ERROR keyword recovery recovery-1280x720.svg: annotations must mention 'nothing is sent'
ERROR keyword recovery recovery-1920x1080.svg: annotations must mention 'nothing is sent'
```
New defect lines:
```text
ERROR keyword recovery recovery-1280x720.svg: annotations must mention 'nothing is sent'
ERROR keyword recovery recovery-1920x1080.svg: annotations must mention 'nothing is sent'
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / keyboard_route_missing

Old defect lines:
```text
ERROR keyword arrange arrange-1280x720.svg: no keyboard route (Ctrl+...) annotated
ERROR keyword arrange arrange-1920x1080.svg: no keyboard route (Ctrl+...) annotated
```
New defect lines:
```text
ERROR keyword arrange arrange-1280x720.svg: no keyboard route (Ctrl+...) annotated
ERROR keyword arrange arrange-1920x1080.svg: no keyboard route (Ctrl+...) annotated
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / responsive_rule_violated

Old defect lines:
```text
ERROR layout compose-1280x720.svg: collapsed panels ['alternatives', 'session', 'mgl', 'generators'] differ from the responsive rule ['alternatives', 'session']
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR layout compose-1280x720.svg: collapsed panels ['alternatives', 'session', 'mgl', 'generators'] differ from the responsive rule ['alternatives', 'session']
ERROR stale compose-1280x720.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / recovery_banner_missing

Old defect lines:
```text
ERROR keyword recovery recovery-1920x1080.svg: banner (what is safe, what is not saved, what to do) missing
ERROR stale recovery-1920x1080.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
New defect lines:
```text
ERROR keyword recovery recovery-1920x1080.svg: banner (what is safe, what is not saved, what to do) missing
ERROR stale recovery-1920x1080.svg: differs from a fresh render of screens.json (run render; never hand-edit)
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 2 defects`

### ux-wireframes / doc_not_listing_screen

Old defect lines:
```text
ERROR doc wireframes.md: generated section markers missing
```
New defect lines:
```text
ERROR doc wireframes.md: generated section markers missing
```
Old last line: `wireframes: 14 SVGs, 88 annotations, 1 defects`  
New last line: `wireframes: 14 SVGs, 88 annotations, 1 defects`

### ux-wireframes / malformed_screens_json

Old defect lines:
```text
ERROR cannot read wireframe inputs: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)
```
New defect lines:
```text
ERROR cannot read wireframe inputs: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)
```
Old last line: `ERROR cannot read wireframe inputs: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)`  
New last line: `ERROR cannot read wireframe inputs: Expecting property name enclosed in double quotes: line 1 column 2 (char 1)`

## ux-baseline (replaces scripts/ux_baseline.py, tests/scripts/test_ux_baseline.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| committed-baseline-verifies | 0 | 0 | 0 | 0 | yes |
| verify-synthetic_baseline_is_clean | 0 | 0 | 0 | 0 | yes |
| verify-missing_label_in_json | 1 | 1 | 1 | 1 | yes |
| verify-missing_label_in_markdown | 1 | 1 | 2 | 2 | yes |
| verify-stale_markdown | 1 | 1 | 1 | 1 | yes |
| verify-unknown_inventory_reference | 1 | 1 | 2 | 2 | yes |
| verify-step_ids_differ_from_mg303 | 1 | 1 | 7 | 7 | yes |
| verify-primary_flag_differs_from_mg303 | 1 | 1 | 3 | 3 | yes |
| verify-primary_total_differs_from_summary | 1 | 1 | 2 | 2 | yes |
| verify-totals_not_sum_of_steps | 1 | 1 | 1 | 1 | yes |
| verify-timing_over_ceiling | 1 | 1 | 1 | 1 | yes |
| verify-timing_summary_mismatch | 1 | 1 | 1 | 1 | yes |
| verify-klm_mismatch | 1 | 1 | 1 | 1 | yes |
| verify-script_error_outcome | 1 | 1 | 1 | 1 | yes |
| verify-missing_environment_field | 1 | 1 | 1 | 1 | yes |
| verify-missing_probe | 1 | 1 | 1 | 1 | yes |
| verify-user_path_leak | 1 | 1 | 1 | 1 | yes |
| verify-targets_table_mismatch | 1 | 1 | 1 | 1 | yes |
| verify-cli_verify_reports_defect | 1 | 1 | 1 | 1 | yes |
| check-rerun_clean | 0 | 0 | 0 | 0 | yes |
| check-rerun_count_drift_detected | 1 | 1 | 1 | 1 | yes |
| check-rerun_outcome_and_discoverability_drift_detected | 1 | 1 | 2 | 2 | yes |
| check-rerun_probe_drift_detected | 1 | 1 | 1 | 1 | yes |
| check-rerun_timing_below_ceiling_is_not_a_defect | 0 | 0 | 0 | 0 | yes |
| check-rerun_tool_exit_3 | 1 | 1 | 1 | 1 | yes |
| check-rerun_output_not_json | 1 | 1 | 1 | 1 | yes |
| render-synthetic (stdout byte-equal: yes) | 0 | 0 | 0 | 0 | yes |

### ux-baseline / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`

### ux-baseline / committed-baseline-verifies

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`

### ux-baseline / verify-synthetic_baseline_is_clean

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`

### ux-baseline / verify-missing_label_in_json

Old defect lines:
```text
DEFECT label: JSON label must be 'automated measurement - not user research'
```
New defect lines:
```text
DEFECT label: JSON label must be 'automated measurement - not user research'
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-missing_label_in_markdown

Old defect lines:
```text
DEFECT label: Markdown does not carry the label
DEFECT markdown: usability-baseline.md is stale (re-run write)
```
New defect lines:
```text
DEFECT label: Markdown does not carry the label
DEFECT markdown: usability-baseline.md is stale (re-run write)
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`

### ux-baseline / verify-stale_markdown

Old defect lines:
```text
DEFECT markdown: usability-baseline.md is stale (re-run write)
```
New defect lines:
```text
DEFECT markdown: usability-baseline.md is stale (re-run write)
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-unknown_inventory_reference

Old defect lines:
```text
DEFECT J2/novice N1: references differ from MG-303
DEFECT J2/novice N1: unknown inventory reference dock:dockDoesNotExist
```
New defect lines:
```text
DEFECT J2/novice N1: references differ from MG-303
DEFECT J2/novice N1: unknown inventory reference dock:dockDoesNotExist
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`

### ux-baseline / verify-step_ids_differ_from_mg303

Old defect lines:
```text
DEFECT J6/novice: KLM prediction does not match the gestures
DEFECT J6/novice: step ids ['N1', 'N2'] differ from MG-303 ['N1', 'N2', 'N3']
DEFECT J6/novice: totals.button_presses is not the sum of its steps
DEFECT J6/novice: totals.clicks is not the sum of its steps
DEFECT J6/novice: totals.points is not the sum of its steps
DEFECT J6/novice: totals.primary is not the sum of its steps
DEFECT J6/novice: totals.steps is not the sum of its steps
```
New defect lines:
```text
DEFECT J6/novice: KLM prediction does not match the gestures
DEFECT J6/novice: step ids ['N1', 'N2'] differ from MG-303 ['N1', 'N2', 'N3']
DEFECT J6/novice: totals.button_presses is not the sum of its steps
DEFECT J6/novice: totals.clicks is not the sum of its steps
DEFECT J6/novice: totals.points is not the sum of its steps
DEFECT J6/novice: totals.primary is not the sum of its steps
DEFECT J6/novice: totals.steps is not the sum of its steps
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 7 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 7 defects`

### ux-baseline / verify-primary_flag_differs_from_mg303

Old defect lines:
```text
DEFECT J1/novice N1: executed primary count does not match the flag
DEFECT J1/novice N1: primary flag differs from MG-303
DEFECT J1/novice: KLM prediction does not match the gestures
```
New defect lines:
```text
DEFECT J1/novice N1: executed primary count does not match the flag
DEFECT J1/novice N1: primary flag differs from MG-303
DEFECT J1/novice: KLM prediction does not match the gestures
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 3 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 3 defects`

### ux-baseline / verify-primary_total_differs_from_summary

Old defect lines:
```text
DEFECT J3/novice: primary total 11 differs from MG-303 summary 10
DEFECT J3/novice: totals.primary is not the sum of its steps
```
New defect lines:
```text
DEFECT J3/novice: primary total 11 differs from MG-303 summary 10
DEFECT J3/novice: totals.primary is not the sum of its steps
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`

### ux-baseline / verify-totals_not_sum_of_steps

Old defect lines:
```text
DEFECT J5/experienced: totals.clicks is not the sum of its steps
```
New defect lines:
```text
DEFECT J5/experienced: totals.clicks is not the sum of its steps
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-timing_over_ceiling

Old defect lines:
```text
DEFECT J1/novice: run took 30001 ms, ceiling 30000 ms
```
New defect lines:
```text
DEFECT J1/novice: run took 30001 ms, ceiling 30000 ms
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-timing_summary_mismatch

Old defect lines:
```text
DEFECT J2/novice: timing summary does not match the samples
```
New defect lines:
```text
DEFECT J2/novice: timing summary does not match the samples
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-klm_mismatch

Old defect lines:
```text
DEFECT J2/novice: KLM prediction does not match the gestures
```
New defect lines:
```text
DEFECT J2/novice: KLM prediction does not match the gestures
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-script_error_outcome

Old defect lines:
```text
DEFECT J6/experienced: outcome 'script_error' (script error or unknown)
```
New defect lines:
```text
DEFECT J6/experienced: outcome 'script_error' (script error or unknown)
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-missing_environment_field

Old defect lines:
```text
DEFECT environment: field 'cpu' missing
```
New defect lines:
```text
DEFECT environment: field 'cpu' missing
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-missing_probe

Old defect lines:
```text
DEFECT probe J1-F5: missing
```
New defect lines:
```text
DEFECT probe J1-F5: missing
```
Old last line: `usability baseline: 12 plans, 4 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 4 probes, 3 runs, 1 defects`

### ux-baseline / verify-user_path_leak

Old defect lines:
```text
DEFECT leak: output contains a path or address fragment 'C:\\Users\'
```
New defect lines:
```text
DEFECT leak: output contains a path or address fragment 'C:\\Users\'
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-targets_table_mismatch

Old defect lines:
```text
DEFECT targets: target table does not match the measured plans
```
New defect lines:
```text
DEFECT targets: target table does not match the measured plans
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / verify-cli_verify_reports_defect

Old defect lines:
```text
DEFECT J1/experienced: totals.dialogs is not the sum of its steps
```
New defect lines:
```text
DEFECT J1/experienced: totals.dialogs is not the sum of its steps
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / check-rerun_clean

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`

### ux-baseline / check-rerun_count_drift_detected

Old defect lines:
```text
DEFECT J4/novice: clicks 5 differs from baseline 4
```
New defect lines:
```text
DEFECT J4/novice: clicks 5 differs from baseline 4
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / check-rerun_outcome_and_discoverability_drift_detected

Old defect lines:
```text
DEFECT J3/experienced E1: discoverability differs from baseline
DEFECT J3/experienced: outcome not_possible differs from baseline completed
```
New defect lines:
```text
DEFECT J3/experienced E1: discoverability differs from baseline
DEFECT J3/experienced: outcome not_possible differs from baseline completed
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 2 defects`

### ux-baseline / check-rerun_probe_drift_detected

Old defect lines:
```text
DEFECT probe J4-F2: observation differs from baseline
```
New defect lines:
```text
DEFECT probe J4-F2: observation differs from baseline
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 1 defects`

### ux-baseline / check-rerun_timing_below_ceiling_is_not_a_defect

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`  
New last line: `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`

### ux-baseline / check-rerun_tool_exit_3

Old defect lines:
```text
DEFECT tool: tool exit 3
```
New defect lines:
```text
DEFECT tool: tool exit 3
```
Old last line: `DEFECT tool: tool exit 3`  
New last line: `DEFECT tool: tool exit 3`

### ux-baseline / check-rerun_output_not_json

Old defect lines:
```text
DEFECT tool: Expecting value: line 1 column 1 (char 0)
```
New defect lines:
```text
DEFECT tool: Expecting value: line 1 column 1 (char 0)
```
Old last line: `DEFECT tool: Expecting value: line 1 column 1 (char 0)`  
New last line: `DEFECT tool: Expecting value: line 1 column 1 (char 0)`

## Result

All cases equal: yes
