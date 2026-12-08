# Contract: `mg_evidence entry` for E15 and E26 (MG-948)

Commands (shared): `entry describe --entry E15|E26`, `entry analyze`, `entry step`, `entry check-result`.

## Steps

| Entry | Step | Answer |
|---|---|---|
| E15 | `plan` | `{log, units: [{unit, canary, outdir, song: {path, text} or null, brief: {path, text} or null, schedule: {path, text} or null, args}], missing: [{unit, status}]}` |

## Constants (describe; none overridable)

- E15: FIXTURES, FLOW_ID, COUNTER_KEYS, METHOD, LIMIT, DEVIATIONS, NETWORK_DLLS, DIAGNOSTIC.
- E26: CONTROL, ARMS, PAIRS, CENSUS_SCHEMA, ARM_TIMEOUT, DEVIATIONS.

## Studio keys read (condition 10)

- E15 catalog (`--help`): result.commands (optional: old `.get` default []); unit replies: payload_categories and
  declared_categories (optional by the old design: absent gives `unobservable:<key>`), transport_attempts and
  network_objects (optional counters), the envelope text for canary counts.
- E26 reads no studio output (bundles of the pipeline only).

## Results

As the old scripts: E15 outcome contrary | not_estimable | support with primary, secondary, coverage; E26 outcome
support | contrary | not_estimable with coverage, family null, moves [], control, primary, secondary; census.json.
