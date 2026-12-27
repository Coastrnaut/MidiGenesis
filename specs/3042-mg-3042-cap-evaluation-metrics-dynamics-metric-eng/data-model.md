# Data model: MG-3042

DynamicsPart: `part` (track name), `role` (roleName), `notes` (int > 0), `meanVelocity` (double), `swell` ("velocity" | "controller" | "both" | "none"), `velocityReadings` (int, bars with notes), `controllerReadings` (int, bars from the first to the last note's bar), `accentSteps` (int).
RoleLevels: `withinRole` = [{role, parts: [{part, meanVelocity}], spread}] for roles with >= 2 parts with notes; `crossRole` = [{role, meanVelocity}] for every role with a part with notes, TrackRole order; `crossRoleSpread` (double; 0 with one role).
DynamicsReport: `parts` (score order), `leftOut` (part names with no notes), `levels`; `empty()` = no part with notes.

Run rule (swell): readings r1..rn in bar order; a run is a maximal stretch with no step against its direction (equal steps allowed); a swell exists when some run has >= 3 readings and |last - first| >= 16. Velocity readings break at a bar without notes. Controller readings: for each of CC7 and CC11 separately, the value in force at the end of each bar, that is the latest event by time below the bar's end, the later stored one at one time (no reading before the controller's first event); either series may give a controller swell.
Accent step: notes in onset order; per onset the loudest note; a step when that velocity >= previous onset's loudest + 12.
