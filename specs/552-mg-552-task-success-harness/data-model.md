# Data model: MG-552

- **Report** (`mg.task.success.v1`): schema, label, method, scripted (true), build_config, source_revision, platform,
  qt_version, host {cpu, logical_cpus, busy_fraction_before | null, load_note}, runs, counts_only, journeys[].
- **Journey**: id, title, goal, feature (MG id), runs[], stats {runs, completed, completion_rate, attempted_steps,
  error_steps, step_error_rate, refused_expected, gap_steps, counts_stable, interactions{clicks, key_chords,
  keystrokes, typed_chars, dialogs, primary, steps}, time_ms {median, min, max} | null}, gaps[] {step, missing, owner}.
- **Run**: index, outcome (`completed` | `completed_with_gaps` | `failed`), elapsed_ms | null, totals (counts),
  steps[], oracles[] {name, ok, detail}, errors[].
- **Step**: id, method (`click`|`keys`|`type`|`menu`|`dialog`|`wait`|`reveal`|`gap`|`launch`), primary, counts
  {clicks, key_chords, keystrokes, typed_chars, dialogs}, outcome (`ok`|`refused_expected`|`error`|`gap`), detail,
  owner (gap only), missing (gap only).
- Rules: completion_rate = (completed + completed_with_gaps) / runs; step_error_rate = error / (ok +
  refused_expected + error); interaction totals identical across runs of a journey; outcome `failed` iff any oracle
  false or any step error; `completed_with_gaps` iff not failed and at least one gap step.
