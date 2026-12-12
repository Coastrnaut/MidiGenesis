# Data model: MG-1272

- LabBandScope: `scope` ("whole_piece" | "as_stated"), `warn` (bool).
- Rule: scope = whole_piece iff origin starts with `calibrated:`; warn = scope == whole_piece and material is a single
  role (any role).
- LabScopeWarning: metric, origin, role (role name of the material).
- LabTarget: + `scope`. LabReport: + `scopeWarnings` (target order, then role order).
