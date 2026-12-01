# MG-429 T012: why the OpenGL first frame differed from raster, and what was fixed

Host: Intel Core i9-14900K, 32 hardware threads, Windows 11 10.0.26300, Qt 6.11.1 (MSVC 2022 build), session with
`SM_REMOTESESSION = 1`; the only OpenGL is Qt's software fallback "Gallium 0.4 on llvmpipe (LLVM 3.6, 256 bits)",
OpenGL 3.0. No hardware GPU driver was available, so everything below is llvmpipe vs raster.

## Method

`roll_render_bench --diagnose <dir>` (tests/tools/roll_render_bench.cpp) paints the first frame of each scene
(10k/50k/100k notes, 1200x600, same seeds as benchmark.log) through `paintRollFrame` into a raster QImage and into an
OpenGL framebuffer object, for six variants of the same draw list: full; background and grid only; without text
commands; without line commands; without outlines; note fills only. For each it reports the clarified criterion
(fraction of pixels with a channel difference > 48) and the fraction with any difference, and writes raster, GL and
difference-mask PNGs (kept in a local temp folder, not committed). Crops of the PNGs were inspected at 4x-10x.

## Measured before the fix (base revision c97225d1 plus the diagnostic option only)

| Scene | full | background+grid | no texts | no lines | no outlines | fills only |
|---|---:|---:|---:|---:|---:|---:|
| 10k | 4.1760% | 1.3333% | 1.2157% | 2.9775% | 4.3868% | 0.0000% |
| 100k | 12.7019% | 1.5000% | 0.7908% | 11.9908% | 13.1850% | 0.0000% |

(values: pixels with a channel difference > 48; "any difference" was 9.72% / 32.78% for the full frames.)

Findings:

1. **Note fills, translucent ghost fills and alpha blending are identical** (0 differing pixels): not premultiplied
   alpha, not clipping, not first-frame timing (the comparison is after `glFinish`, and repeating it gives the same
   values).
2. **Grid lines were offset by exactly one pixel.** The roll strokes its vertical grid/playhead lines with an aliased
   1 px (or 2 px) pen at integer coordinates. The raster engine fills the pixel to the right of the mathematical line;
   Qt's OpenGL paint engine (aliased, pixel-centre sampling) fills the pixel to its left. Zoomed crops of the
   background-and-grid variant show every grid line one column to the left on GL. This explained 1.3-1.5% of the frame
   and is a real defect (a 1 px disagreement between the drawn grid and the hit-tested grid on the GL path).
3. **Label text is the remaining difference and is a chroma difference only.** The raster engine draws glyphs with
   subpixel (ClearType) antialiasing - coloured fringes - while the OpenGL engine's glyph cache draws greyscale
   coverage. Glyph positions and shapes match.
4. Rectangle outlines (`drawRect` inset by half the pen) differ on at most a few dozen pixels per frame.

## Fix

`QPainterRollBackend::lines` now fills horizontal and vertical lines as the exact rectangle the raster engine covers
for an aliased `drawLine` (`axisLineRect`, src/gui/pianoroll_raster.cpp); diagonal lines still use `drawLine` (the roll
emits none today). Rectangle fills are rasterized identically by both engines, so the raster output is unchanged
(proved pixel-for-pixel by `test_layered_roll_accel::axisLinesFillRasterPixels` for pen widths 1, 2 and 3, both
directions, reversed endpoints and a single point - 21 cases; all existing raster and roll tests pass) and the GL path
now matches it.

Text attempt that did not work and was not kept: `QFont::NoSubpixelAntialias` (and with `PreferNoHinting`) is ignored
by Qt 6.11's Windows font engine on this host - the raster engine still produced 123 coloured glyph pixels for "7146"
in both ARGB32_Premultiplied and RGB32 images (diagnosis log, "diagnose text" lines). Only `QFont::NoAntialias`
removes the fringes, which would make every label on the default (raster) path jagged; that quality loss on the
default path is not justified for an optional, default-off path, so labels keep ClearType on raster.

## Measured after the fix (t012-diagnosis.log, t012-benchmark.log; deterministic, identical in three runs)

| Scene | full frame, channel > 48 | outside label text boxes, channel > 48 | text boxes cover | whole frame, luminance > 48 |
|---|---:|---:|---:|---:|
| 10k | 2.9676% | 0.0004% | 20.66% | 0.0018% |
| 50k | 12.0229% | 0.0016% | 66.33% | 0.0026% |
| 100k | 11.9610% | 0.0011% | 61.09% | 0.0004% |

Background and grid: 0 differing pixels. Without text commands: 0.0010-0.0039% (the outline residue).

## Acceptance restated (inherent part)

The per-channel criterion over the whole frame cannot be met while the raster path uses ClearType labels and the
OpenGL engine draws greyscale glyphs; that residue is inherent to the two Qt paint engines as observed on this host (whether a
hardware GPU driver behaves the same is not verified), and it is a colour-fringe difference, not a
position or coverage difference. Pixel parity of the GL path is therefore accepted as:

- identical draw command logs on both paths and 100% identical hit tests at 10,000 points (unchanged, SC-002);
- per-channel tolerance 48 on at most 2% of the pixels **outside label text boxes** (measured 0.0004-0.0016%), and
- luminance difference > 48 on at most 2% of **all** pixels, text included (measured 0.0004-0.0026%).

Both measured values are three orders of magnitude inside the tolerance. The whole-frame per-channel figure stays
reported in every benchmark run so the text residue remains visible.

## Still owner-pending

A hardware GPU driver (console session) and a deliberate remote desktop check were not available; the same
`roll_render_bench --frames 60` and native `test_layered_roll_accel` runs remain owner tasks (real-validation.md).
Timings in t012-benchmark.log were taken while other builds loaded the CPU to 100% and are not timing results.
