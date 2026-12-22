# Data model: MG-2778

## Configure preset (read from `CMakePresets.json` `configurePresets[]`)
| Field | Use |
|---|---|
| `name` | identity |
| `inherits` | string or list; followed to find the chain |
| `condition.lhs` / `rhs` | `${hostSystemName}` equal to `Darwin` marks a macOS root |
| `description` | must contain the value (base only) |
| `cacheVariables.CMAKE_OSX_DEPLOYMENT_TARGET` | the value; present only in `macos-base` |

Derived: **macOS preset** = own Darwin condition, or chain reaches one. **Value** = `MAJOR.MINOR[.PATCH]`, MAJOR >= 26.

## Planted copy
| Part | Planted fault | Expected |
|---|---|---|
| ac01 | key removed from `macos-base` (MG-983 passed state) | refused |
| ac01 | value `latest` | refused |
| ac01 | value `14.4` | refused |
| ac01 | description without the value | refused |
| ac02 | `macos-appleclang` sets the key to "" | refused |
| ac02 | `macos-appleclang-core` sets the key to the same value | refused |
| ac02 | new preset with own Darwin condition, no chain to `macos-base` | refused |
| ac02 | `windows-msvc` sets the key | refused |
