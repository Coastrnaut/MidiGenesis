# MG-844 (R6-268) parity record

Old: the Python check (`python -I scripts/<file> --root DIR [args]`; ux_inventory.py through its main() with run_tool fed from the recorded live JSON files). New: `mg_repo_check <subcommand> --root DIR [args]`. Executable: `mg_repo_check.exe`. Defect lines (prefixes ERROR, DEFECT, ORPHAN, DRIFT, UNRESOLVED, ORACLE) are compared sorted; summary and hint lines are not defects. Planted fixtures: `mg_repo_check <subcommand> --plant DIR`.

## ux-gui-inventory (replaces scripts/ux_gui_inventory.py, library of ux-capability and ia-catalogue)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| current-tree --json | 0 | 0 | 0 | 0 | yes |

ux-gui-inventory text output byte-identical: yes
ux-gui-inventory --json output byte-identical: yes

## ux-capability (replaces scripts/ux_capability_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| bad_header | 1 | 1 | 2 | 2 | yes |
| bad_level | 1 | 1 | 1 | 1 | yes |
| bad_workspace | 1 | 1 | 1 | 1 | yes |
| baseline_passes | 0 | 0 | 0 | 0 | yes |
| duplicate_row | 1 | 1 | 1 | 1 | yes |
| empty_path | 1 | 1 | 1 | 1 | yes |
| ia_missing_header_element | 1 | 1 | 1 | 1 | yes |
| ia_missing_workspace | 1 | 1 | 1 | 1 | yes |
| inventory_name_unmapped | 1 | 1 | 1 | 1 | yes |
| inventory_present_and_mapped | 0 | 0 | 0 | 0 | yes |
| inventory_unreadable | 1 | 1 | 1 | 1 | yes |
| orphan_new_control_in_source | 1 | 1 | 1 | 1 | yes |
| orphan_new_dock | 1 | 1 | 1 | 1 | yes |
| orphan_row_removed | 1 | 1 | 1 | 1 | yes |
| professional_without_route | 1 | 1 | 1 | 1 | yes |
| provider_surface_visible_by_default | 1 | 1 | 1 | 1 | yes |
| stale_row | 1 | 1 | 1 | 1 | yes |
| steps_out_of_range | 1 | 1 | 1 | 1 | yes |
| unknown_naming_site | 1 | 1 | 1 | 1 | yes |
| wrong_kind | 1 | 1 | 1 | 1 | yes |

### ux-capability / bad_header

```text
ERROR field header: capability table header not found
ERROR field header: line 49 must be '| Object | Kind | Current location | Workspace | Level | Discovery path | Steps | Notes |'
```

### ux-capability / bad_level

```text
ERROR field actionUndo: level 'Expert' not in ['AI-first', 'Both', 'Professional']
```

### ux-capability / bad_workspace

```text
ERROR field actionUndo: workspace 'Mixer' not in ['Analyze', 'Arrange', 'Compose', 'Edit', 'Global', 'History']
```

### ux-capability / duplicate_row

```text
ERROR duplicate actionUndo: rows at lines 186 and 187
```

### ux-capability / empty_path

```text
ERROR field actionUndo: empty discovery path
```

### ux-capability / ia_missing_header_element

```text
ERROR ia header: global header element 'Save state' not defined
```

### ux-capability / ia_missing_workspace

```text
ERROR ia History: missing '### History workspace' section
```

### ux-capability / inventory_name_unmapped

```text
ERROR inventory mg302OnlyWidget: named in baseline-inventory.json but has no capability row
```

### ux-capability / inventory_unreadable

```text
ERROR inventory baseline-inventory.json: unreadable (Expecting property name enclosed in double quotes: line 1 column 2 (char 1))
```

### ux-capability / orphan_new_control_in_source

```text
ERROR orphan brandNewControl: control in panels.cpp has no capability row
```

### ux-capability / orphan_new_dock

```text
ERROR orphan dockSurprise: dock in mainwindow.cpp has no capability row
```

### ux-capability / orphan_row_removed

```text
ERROR orphan actionSave: action in mainwindow.cpp has no capability row
```

### ux-capability / professional_without_route

```text
ERROR reach wbOps: Professional-only row needs an AI-first route (view, menu, level switch, command search, ctrl+) in its path
```

### ux-capability / provider_surface_visible_by_default

```text
ERROR reach studioMaxCost: provider/credential/budget surface must not be visible by default (steps >= 1, FR-012)
```

### ux-capability / stale_row

```text
ERROR stale actionGone: mapped but not found in src/gui
```

### ux-capability / steps_out_of_range

```text
ERROR field actionUndo: steps '4' must be an integer 0..3
```

### ux-capability / unknown_naming_site

```text
ERROR extractor panels.cpp: unrecognized non-literal naming site 'open->setObjectName("libraryOpen"); y->setObjectName(someVariable);' (extend ux_gui_inventory.py)
```

### ux-capability / wrong_kind

```text
ERROR field dockTracks: kind 'action' but source kind is 'dock'
```

## ia-catalogue (replaces scripts/ia_catalogue_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| bad_contextual | 1 | 1 | 1 | 1 | yes |
| bad_frequency | 1 | 1 | 1 | 1 | yes |
| duplicate | 1 | 1 | 1 | 1 | yes |
| feature | 1 | 1 | 2 | 2 | yes |
| feature_round3 | 1 | 1 | 2 | 2 | yes |
| group | 1 | 1 | 2 | 2 | yes |
| help_empty | 1 | 1 | 2 | 2 | yes |
| help_id | 1 | 1 | 2 | 2 | yes |
| help_long | 1 | 1 | 2 | 2 | yes |
| help_prefix | 1 | 1 | 2 | 2 | yes |
| malformed_catalogue | 1 | 1 | 1 | 1 | yes |
| missing_home | 1 | 1 | 1 | 1 | yes |
| missing_inventory | 1 | 1 | 1 | 1 | yes |
| missing_keys | 1 | 1 | 1 | 1 | yes |
| missing_purpose | 1 | 1 | 1 | 1 | yes |
| missing_roles_source | 1 | 1 | 1 | 1 | yes |
| missing_users | 1 | 1 | 1 | 1 | yes |
| orphan | 1 | 1 | 2 | 2 | yes |
| orphan_covered_action | 1 | 1 | 1 | 1 | yes |
| orphan_tab | 1 | 1 | 2 | 2 | yes |
| owner | 1 | 1 | 4 | 4 | yes |
| reachable | 1 | 1 | 1 | 1 | yes |
| reachable_not_built | 1 | 1 | 2 | 2 | yes |
| retire_no_reason | 1 | 1 | 1 | 1 | yes |
| stale_markdown | 1 | 1 | 1 | 1 | yes |
| unknown_group_home | 1 | 1 | 1 | 1 | yes |
| unknown_home_type | 1 | 1 | 1 | 1 | yes |
| unknown_page | 1 | 1 | 1 | 1 | yes |
| unknown_section | 1 | 1 | 1 | 1 | yes |
| valid_catalogue_passes | 0 | 0 | 0 | 0 | yes |
| view_only_palette | 1 | 1 | 2 | 2 | yes |
| view_only_panels | 1 | 1 | 2 | 2 | yes |
| view_only_view_menu | 1 | 1 | 2 | 2 | yes |

### ia-catalogue / bad_contextual

```text
DEFECT home tab:dockComposer/brief: contextual target 'create' must be <page|header|start>/<region>
```

### ia-catalogue / bad_frequency

```text
DEFECT missing menu:File: frequency 'daily' invalid
```

### ia-catalogue / duplicate

```text
DEFECT duplicate action:actionNew: listed by action:actionNew and dock:dockRoles
```

### ia-catalogue / feature

```text
DEFECT feature menu:File: 'MG-999' is not a feature of docs/lab/engineering/rounds/round4/round4-plan.md
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / feature_round3

```text
DEFECT feature menu:File: 'MG-406' is not a feature of docs/lab/engineering/rounds/round4/round4-plan.md
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / group

```text
DEFECT group dock:dockTracks: panel needs a Panels group (got 'None')
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / help_empty

```text
DEFECT help menu:File: no help text
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / help_id

```text
DEFECT help menu:File: help text names an object id ('dockTracks')
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / help_long

```text
DEFECT help menu:File: help text has 239 characters (max 200)
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / help_prefix

```text
DEFECT help menu:File: help text names an object id ('action:')
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / malformed_catalogue

```text
DEFECT input catalogue: <root>/docs/lab/engineering/rounds/round4/ux/ia-catalogue.json cannot be read (Expecting property name enclosed in double quotes: line 1 column 2 (char 1))
```

### ia-catalogue / missing_home

```text
DEFECT missing menu:File: no home (type and target)
```

### ia-catalogue / missing_inventory

```text
DEFECT input inventory: <root>/docs/lab/engineering/rounds/round3/ux/inventory.json is missing
```

### ia-catalogue / missing_keys

```text
DEFECT missing menu:File: no keys
```

### ia-catalogue / missing_purpose

```text
DEFECT missing menu:File: no purpose
```

### ia-catalogue / missing_roles_source

```text
DEFECT input tabs:roles: <root>/src/gui/role_views_host.cpp cannot be read ([Errno 2] No such file or directory: '<root>\\src\\gui\\role_views_host.cpp')
```

### ia-catalogue / missing_users

```text
DEFECT missing menu:File: users must be a non-empty subset of ['composer', 'developer', 'new_user', 'producer', 'reviewer']
```

### ia-catalogue / orphan

```text
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
ORPHAN dialog:About
```

### ia-catalogue / orphan_covered_action

```text
ORPHAN action:actionShowTracks
```

### ia-catalogue / orphan_tab

```text
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
ORPHAN tab:dockRoles/catalog
```

### ia-catalogue / owner

```text
DEFECT owner control:dockTracks/list: owner 'dock:dockTracks' is not catalogued
DEFECT owner shortcut:dock:dockTracks/Alt+T: owner 'dock:dockTracks' is not catalogued
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
ORPHAN dock:dockTracks
```

### ia-catalogue / reachable

```text
DEFECT reachable menu:File: moved by built feature MG-596 but not reachable
```

### ia-catalogue / reachable_not_built

```text
DEFECT reachable menu:File: moved by built feature MG-596 but not reachable
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / retire_no_reason

```text
DEFECT home menu:File: a retired item needs a reason
```

### ia-catalogue / stale_markdown

```text
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
```

### ia-catalogue / unknown_group_home

```text
DEFECT home dock:dockRoles: Panels group 'x' unknown
```

### ia-catalogue / unknown_home_type

```text
DEFECT home menu:File: home type 'menu' unknown
```

### ia-catalogue / unknown_page

```text
DEFECT home menu:File: Studio page 'mix' unknown
```

### ia-catalogue / unknown_section

```text
DEFECT home tab:dockProviders/setup: settings section 'x' unknown
```

### ia-catalogue / view_only_palette

```text
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
DEFECT view_only action:actionNew: primary item homed only in 'palette: -'
```

### ia-catalogue / view_only_panels

```text
DEFECT stale_md docs/lab/engineering/rounds/round4/ux/ia-catalogue.md: differs from the rendering (run with --write-md)
DEFECT view_only action:actionNew: primary item homed only in 'panels: edit'
```

### ia-catalogue / view_only_view_menu

```text
DEFECT home action:actionNew: contextual target 'View > Panels' must be <page|header|start>/<region>
DEFECT view_only action:actionNew: primary item homed only in 'contextual: View > Panels'
```

ia-catalogue rendered markdown byte-identical on every planted case: yes

## ux-inventory (replaces scripts/ux_inventory.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| check_changed_entry | 1 | 1 | 2 | 2 | yes |
| check_clean | 0 | 0 | 0 | 0 | yes |
| check_missing_json | 1 | 1 | 1 | 1 | yes |
| check_missing_main_window | 2 | 2 | 1 | 1 | yes |
| check_oracle_mismatch | 1 | 1 | 1 | 1 | yes |
| check_other_qt_minor | 0 | 0 | 0 | 0 | yes |
| check_path_leak | 2 | 2 | 1 | 1 | yes |
| check_removed_entry | 1 | 1 | 2 | 2 | yes |
| check_stale_md | 1 | 1 | 1 | 1 | yes |
| check_unreadable_json | 1 | 1 | 1 | 1 | yes |
| check_unresolved_reference | 1 | 1 | 1 | 1 | yes |
| generate_merges_dialogs | 0 | 0 | 0 | 0 | yes |
| screenshots_hash_mismatch | 2 | 2 | 1 | 1 | yes |
| screenshots_split_by_size | 0 | 0 | 0 | 0 | yes |

### ux-inventory / check_changed_entry

```text
DRIFT changed action:actionNew
DRIFT file docs/lab/engineering/rounds/round3/ux/inventory.json differs from the regenerated inventory
```

### ux-inventory / check_missing_json

```text
DRIFT cannot read docs/lab/engineering/rounds/round3/ux/inventory.json: [Errno 2] No such file or directory: '<root>\\docs\\lab\\engineering\\rounds\\round3\\ux\\inventory.json'
```

### ux-inventory / check_missing_main_window

```text
ERROR [Errno 2] No such file or directory: '<root>\\src\\gui\\mainwindow.cpp'
```

### ux-inventory / check_oracle_mismatch

```text
ORACLE actions differ: source-only ['actionGhost'], live-only []
```

### ux-inventory / check_path_leak

```text
ERROR path-like text in inventory at $.actions[0].status_tip
```

### ux-inventory / check_removed_entry

```text
DRIFT added dock:dockB
DRIFT file docs/lab/engineering/rounds/round3/ux/inventory.json differs from the regenerated inventory
```

### ux-inventory / check_stale_md

```text
DRIFT file docs/lab/engineering/rounds/round3/ux/inventory.md differs from the regenerated rendering
```

### ux-inventory / check_unreadable_json

```text
DRIFT cannot read docs/lab/engineering/rounds/round3/ux/inventory.json: Expecting value: line 1 column 1 (char 0)
```

### ux-inventory / check_unresolved_reference

```text
UNRESOLVED action:actionInvented (in baseline-review.md)
```

### ux-inventory / screenshots_hash_mismatch

```text
ERROR hash mismatch for a.png
```

ux-inventory files written by generate/screenshots byte-identical on every planted case: yes

### ux-inventory build fixtures (generator bytes)

| Fixture | JSON identical | Markdown identical |
|---|---|---|
| base | yes | yes |
| duplicate_mnemonics | yes | yes |
| leak0 | yes | yes |
| leak1 | yes | yes |
| leak2 | yes | yes |
| leak3 | yes | yes |
| local_shortcut_shadow | yes | yes |
| spoken_names | yes | yes |
| url_status_tip | yes | yes |

Real live enumeration (live0.json of the current studio): build JSON identical yes, markdown identical yes.

Overall: every case agrees.
