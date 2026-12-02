# Research: MG-598 Command palette

No new external source; decisions rest on the MG-583 onboarding research (docs/round4/research/onboarding-and-ia.md:
palette built from the same actions as the menus, category prefixes, visible shortcuts, "Open panel: ..." entries) and
the MG-584 information architecture (docs/round4/ux/information-architecture.md section 2.6). Source range S1080..S1089
was reserved for this agent and is not used.

## Decision 1: How the catalogue reaches the running studio

- **Decision**: Embed `docs/round4/ux/ia-catalogue.json` as bytes in mg_core at configure time (as MG-410 does for
  design tokens) and parse it with the core `mg::Json` parser.
- **Rationale**: Single source; Qt-free, so the core check and MG-599/MG-605 reuse it; no runtime file reads.
- **Alternatives**: Qt resource (Qt-only, core could not test it); generated C++ tables (a second representation that
  can drift); reading the file at runtime (missing in installs).

## Decision 2: Which text is the description

- **Decision**: catalogue `help`.
- **Rationale**: user-facing, at most 200 characters, checked by MG-584 to contain no internal ids; `purpose` holds
  feature ids such as "(MG-399)".
- **Alternatives**: `purpose` (internal ids shown to people); both (duplicated, longer rows).

## Decision 3: Inventory commands and their owner item

- **Decision**: For a shell, inventory commands are catalogue `action:` items in that shell plus `action:` ids in the
  `covers` of items in that shell, excluding retired items. The owner of a command is its own item, else the first
  covering item. A panel owner turns the command into that panel's "Open panel" entry; a settings owner makes it a
  "Settings" entry; otherwise it is a command entry under its top menu.
- **Rationale**: Matches the catalogue's coverage model (MG-584 checker) and the MG-583 "Open panel" decision; no
  duplicates for View > Roles / View > Panels show commands.

## Decision 4: Seams for MG-597 and MG-601

- **Decision**: Two std::function routes on the palette, defaults in `src/gui/palette_routes.cpp`.
- **Rationale**: Parallel features install their route without editing palette code; the default keeps everything
  reachable today.

## Decision 5: Drift test

- **Decision**: GUI test compares the palette of each shell against the source-tree catalogue file and compares the
  embedded bytes with the file (stale build detection).
- **Alternatives**: A Python static check (cannot see live QActions).
