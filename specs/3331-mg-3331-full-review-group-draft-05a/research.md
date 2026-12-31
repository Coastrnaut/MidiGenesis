# Research: MG-3331

## R1 Where an override comes from
- Finding: arrangement.cpp:436-437 sets a cell's params from the track and then from its IN block. A value given there reaches
  the engine as an explicit parameter. Section values reach the cell as energyStart and energyEnd (line 440), or as density.
- Decision (2026-12-25, research): "overridden" means that the cell's own value stays while the control moves. It is a cause apart
  from the result: with energy the MG-894 ramp still moves the velocities, so `overridden` then stands beside `changed`.
- Alternatives considered: tracing the engine's own reads (rejected: the engines would need instrumenting, which is out of
  scope).

## R2 Inactive and engine-independent paths
- Finding: section energy also moves velocities through the MG-894 ramp, whatever the engine.
- Decision: `inactive` needs both the missing ParamSpec and identical notes. Any change makes the result `changed`, so a
  ramp-only response is never hidden.

## R3 Clamping
- Finding: the plan checker refuses out-of-range values (`mgl.sem.param_range`), and plan set refuses them as a usage error.
  The only silent-looking change of a valid value is the rounding of truncated parameters, which is warned about since MG-653.
- Decision: out of range is refused with the range named (US3 scenario 1), and rounding is the `rounded` cause. The draft's
  "density 1.4 clamped to 1.0" becomes the refusal, because the product never clamps it.

## R4 Loader seam
- Decision: the core takes the compile as a function, so the check program can run on the real loader linked through mg_core
  where it is available, and on a planted loader for the `unavailable` case.
