# Data model: MG-3381

**KeyResolution** (ai.h): `stated` (bool), `matched` (text), `announcement` (text), new `modeStated` (bool, default false).
- `stated == false` implies `modeStated == false`.
- `modeStated` copies `StatedKey.modeStated` of the first stated key; the Round1 grammar always yields true.
- announcement: mode stated -> `key E minor (stated "in E minor")`; bare tonic -> `key E major (tonic stated "in E"; mode not stated, major by default)`.
