# Contract: `midigenesis_studio --profile <folder>`

## Arguments

- `--profile <folder>` or `--profile=<folder>`, once, in any position, together with every other option.
- The word after `--profile` is the folder unless it begins with `--`; then the folder is missing.
- A relative folder is taken from the current folder of the start.
- Any other argument that begins with `--profile`, in capital or small letters, is refused. The value of `--workspace` and `--monitor` is not looked at as
  an option.

## Output

- Refusal: one line on the error output, `midigenesis_studio: <reason> [<code>]`; exit code 2. No window. In a start without
  a smoke option the same text is also shown in a message box.
- `--smoke-window` with an own profile prints a second line: `own profile: <folder>`. The first line stays as it is.

## Window

- Status bar, lasting, object name `ownProfileNote`: `Own profile: <folder's name>. Keys are forgotten when the studio
  closes.` Tooltip and accessible description: the full folder.
- Every text that names Windows Credential Manager without the switch says `this studio's memory (forgotten when it closes)`
  instead; `... Credential Manager key` becomes `key in this studio's memory (forgotten when it closes)`.

## Starters

Each gives `--profile` a scratch folder of its own.

| Starter | Scratch folder |
|---|---|
| `studio.startup`, `studio.startup_classic`, `studio.startup_unknown_shell` | `<build>/studio_profiles/<test>` |
| `studio.startup_workspace`, `studio.startup_own_profile` | in the script's work folder |
| `release.offline_smoke`, `release.offline_pre_acceptance` | in the probe's temporary folder |
| `gui.studio_missing_runtime` (three starts) | in the test's temporary folder |
| `check-package --launch` | a temporary folder of the check |
| `tests/macos/bundle_smoke.cmake`, `linux-ci.yml` package smoke | in the clean home, in the runner's temporary folder |

## Guard `build.studio_own_profile`

`cmake -DSOURCE=<repository> -DWORK=<folder> -P tests/cmake/studio_own_profile_test.cmake`

- Passes with `studio_own_profile: OK (<n> starts use an own profile, ...)`.
- Fails with one line per finding: `studio_own_profile: FAIL <file>:<line>: <what>`.
