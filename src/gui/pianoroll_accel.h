#pragma once
// MG-429 optional accelerated presentation of the layered roll. The roll (LayeredRollWidget) keeps all input, view
// state and hit testing; when the Qt-free decideBackend() chooses the accelerated path, a RollGlSurface child
// (QOpenGLWidget, transparent for input, no focus) covers the roll and paints the SAME draw list with the SAME
// paintDrawList() routine through a QPainter on OpenGL (Qt 2D painting example pattern). Otherwise, and after any
// context failure or loss, the raster path paints. probeRendering() inspects the running system without network or
// driver changes: remote session (Windows SM_REMOTESESSION), whether an OpenGL context can be created on an offscreen
// surface, its version and renderer/vendor strings. Built without the Qt OpenGL widgets module, the probe reports
// moduleAvailable = false and only the raster path exists.
#include <QWidget>

#include "midigenesis/pianoroll/backend_select.h"
#include "midigenesis/pianoroll/drawlist.h"

#if defined(MG_HAVE_QT_OPENGL)
#include <QOpenGLWidget>
#endif

namespace mg::gui {

class LayeredRollWidget;

bool isRemoteSession();
// Real probe of this process's platform (cached after the first call; `refresh` forces a new probe).
mg::roll::RenderProbe probeRendering(bool refresh = false);
// MG-2329: OpenGL turned off for the whole start (--no-gl). The probe then makes no context and every roll draws in
// software with the reason gl_turned_off, whatever its preference. Off by default.
void setOpenGlTurnedOff(bool off);
bool openGlTurnedOff();
int probeContextAttempts();  // how often a probe of this process tried to make an OpenGL context
// MG-549: true in a Remote Desktop session, including RemoteFX vGPU sessions (SM_REMOTESESSION or a session id other
// than Terminal Server\GlassSessionId). Cheap: one metrics call and at most one registry read.
bool isRemoteSessionNow();
// One line for logs: "OpenGL 4.6 NVIDIA ...; vendor ...; remote session no".
QString describeProbe(const mg::roll::RenderProbe& p);

// Paints `list` exactly as the raster widget does; `tee` receives every call (tests compare with the recording oracle).
void paintRollFrame(QPainter& painter, const mg::roll::DrawList& list, mg::roll::RenderBackend* tee = nullptr);

#if defined(MG_HAVE_QT_OPENGL)
class RollGlSurface : public QOpenGLWidget {
    Q_OBJECT
public:
    explicit RollGlSurface(LayeredRollWidget* roll);
    int frames() const { return frames_; }
    bool contextFailed() const { return failed_; }

signals:
    void contextLost();  // initialization failed or the context is about to be destroyed while in use

protected:
    void initializeGL() override;
    void paintGL() override;

private:
    LayeredRollWidget* roll_;
    int frames_ = 0;
    bool failed_ = false;
};
#endif

}  // namespace mg::gui
