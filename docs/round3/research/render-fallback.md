# Research notes: MG-549 Render fallback

Sources: S421 (Qt QOpenGLWidget, recorded by MG-407), S819 (Microsoft Detecting the Remote Desktop Services environment); MG-429's sources
for the render path. Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S421 QOpenGLWidget | the context can be destroyed and recreated; initializeGL runs again; aboutToBeDestroyed is the cleanup hook; isValid false until shown | the GL surface is a disposable presentation; all editing state stays in the roll, so a loss falls back without losing work | recreate the surface on loss (flapping); state in the surface | `test_render_fallback`, `test_layered_roll_accel` |
| S819 Remote Desktop detection | remote sessions should drop graphic effects; SM_REMOTESESSION misses RemoteFX vGPU sessions; compare the session id with GlassSessionId | check both every 2 s while accelerated to catch a connection made after start | WTS session notifications; SM_REMOTESESSION only (MG-429) | `test_render_fallback` (simulated reader) |

## What was built (on top of MG-429)

- `describeFallback(before, after)` and `fallbackReasonText(reason)` (mg_core): one plain sentence for an accelerated ->
  software transition ("Piano roll drawing switched to software rendering: the graphics context was lost. Editing is
  unchanged."), nothing for any other pair or for a deliberate switch to Off; `kRemoteRecheckMs = 2000`.
- `gui::isRemoteSessionNow()`: SM_REMOTESESSION or a process session id other than `GlassSessionId` (RemoteFX); used by
  the render probe and by a 2 s watch that runs only while the accelerated path is chosen. A remote session switches
  the roll to software (reason remote_session) for the rest of the session; there is no automatic return.
- `LayeredRollWidget::renderFallback(text)` once per transition; the studio posts it as a polite alert (status text and
  accessibility announcement, never focus or a window). The roll's accessible description already names the drawing
  path (MG-429) and follows the change.

## Evidence (`.autonomy/evidence/MG-549/`) - SIMULATED

The test host runs the offscreen platform without an OpenGL context; context loss is simulated through the existing
MG-429 hook and a remote session through an injected reader; the GL surface is not created in these tests (decision
logic only). Results: a drag spanning the simulated loss committed the same song (canonical JSON equal) as the raster-only control, with equal selection, viewport and accessible note list; exactly one fallback notice, none for a second loss or with the preference Off; the injected remote session was detected 1,787 ms after it began (2 s interval); no automatic return after it ended; the studio posted the sentence as a polite alert (AlertKind::Rendering).

## Owner-pending (not claimed)

- A real GPU driver reset or device removal during editing, on hardware with a working OpenGL driver.
- A real Remote Desktop connection (and a RemoteFX vGPU session) made while the studio runs with acceleration On/Auto.

## Limits

- Identical consecutive fallback alerts are deduplicated by the alert centre (MG-537): if the person turns acceleration
  back on and the same loss happens again, the second identical sentence is shown only as the accessible description.
- The 2 s poll may leave up to 2 s of accelerated drawing in a fresh remote session (MG-429's start-up probe already
  covers sessions that were remote when the studio started).
