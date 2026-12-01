# Research: MG-429 Rendering acceleration

- **Decision**: Keep QPainter as the single painting API and present it either on the raster widget or on a
  QOpenGLWidget (QPainter over OpenGL), as in the Qt 2D painting example (already registered sources for
  QOpenGLWidget and the 2D painting example). **Rationale**: one draw list, one painter routine, identical semantics.
  **Alternatives**: custom GL batching (larger divergence; only if measurements justify), QRhiWidget (newer Qt, research only).
- **Decision**: Detect remote sessions with the Windows session metric (S666) and refuse acceleration there.
  **Rationale**: remote sessions commonly lack GPU acceleration; the raster path is predictable.
- **Decision**: Treat software GL renderers (Qt's opengl32sw fallback, GDI Generic, Basic Render Driver) as
  "software_renderer" for Auto (S667 describes Qt's software OpenGL fallback on Windows). **Rationale**: no expected benefit.
- **Decision**: Default Off; Auto/On opt-in. **Rationale**: Round 3 rule (raster first, benchmark), no unmeasured claims.
