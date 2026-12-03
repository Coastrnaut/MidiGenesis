# Research notes: MG-407 Render architecture

Sources: S420, S421, S422, S423, S424, S429 (docs/lab/engineering/research/sources.json). Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S420 Qt QPainter | Raster and OpenGL 2 are the tuned backends; solid rect fills and simple transforms are fast; raster coordinates beyond about ±2^15 are not guaranteed | Draw list of solid rects, lines and text, integer coordinates clipped to [-64, extent+64] | World-transform tick coordinates | `core.pianoroll_scene` clipping assertions |
| S421 Qt QOpenGLWidget | QPainter usable in paintGL; context may be recreated; composition on GUI thread | Accelerated backend = QOpenGLWidget calling the same paint routine; scene owns no GPU resources | Native GL draw calls | Not implemented (hook only); raster test proves paint-target independence |
| S422 Qt 2D painting example | One helper paint function drives a QWidget and a QOpenGLWidget | Single `paintDrawList(QPainter&, ...)` | Separate paint code per backend | `test_layered_roll_raster`: QImage vs replayed QPicture identical |
| S423 Qt Graphics View | One object per item, BSP index, topmost-first discovery, view/scene mapping | Qt-free per-track interval index; topmost-first hit order | QGraphicsScene with per-note items (rejected: unbounded objects, float coordinates, Qt in model) | Brute-force oracle over 1,000 windows |
| S424 Qt coordinate system | Logical to physical mapping; aliased pen and QRect edge conventions | Half-open integer rects filled without pen so drawn edges equal hit edges | QRectF with pens | Pixel sampling at rect edges |
| S429 Qt QRhiWidget | Qt 6.7+, portable GPU APIs, no compatibility guarantee for QRhi | Research only on the Qt 6.5 baseline | Mandate QRhi | Backend interface has no GPU-API types |

## Limits

- No timing measurements are made in MG-407; the 100k-note frame-time target is measured in MG-542..MG-551.
- The accelerated path is unverified (no implementation); driver and remote-desktop behaviour is untested.
