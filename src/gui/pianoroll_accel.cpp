// MG-429 optional accelerated presentation of the layered roll and the rendering probe.
#include "pianoroll_accel.h"

#include <QPainter>

#include "pianoroll_raster.h"

#if defined(MG_HAVE_QT_OPENGL)
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#endif

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace mg::gui {

using namespace mg::roll;

// MG-549 (S819): SM_REMOTESESSION reports a RemoteFX vGPU remote session as local, so a session whose id differs from
// Terminal Server\GlassSessionId (the local console session) is remote too. A missing key keeps the metrics answer.
bool isRemoteSessionNow() {
#if defined(_WIN32)
    if (GetSystemMetrics(SM_REMOTESESSION) != 0) return true;
    DWORD glass = 0, size = sizeof(glass);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\Terminal Server", L"GlassSessionId", RRF_RT_REG_DWORD,
                     nullptr, &glass, &size) != ERROR_SUCCESS)
        return false;
    DWORD current = 0;
    if (!ProcessIdToSessionId(GetCurrentProcessId(), &current)) return false;
    return current != glass;
#else
    return false;
#endif
}

bool isRemoteSession() { return isRemoteSessionNow(); }

namespace {
bool glOff = false;
int contextAttempts = 0;
}  // namespace

void setOpenGlTurnedOff(bool off) { glOff = off; }
bool openGlTurnedOff() { return glOff; }
int probeContextAttempts() { return contextAttempts; }

RenderProbe probeRendering(bool refresh) {
    if (glOff) {
        RenderProbe off;
        off.remoteSession = isRemoteSession();
        off.glTurnedOff = true;
        return off;
    }
    static bool have = false;
    static RenderProbe cached;
    if (have && !refresh) return cached;
    RenderProbe p;
    p.remoteSession = isRemoteSession();
#if defined(MG_HAVE_QT_OPENGL)
    p.moduleAvailable = true;
    QOpenGLContext ctx;
    QOffscreenSurface surface;
    surface.create();
    ++contextAttempts;
    if (ctx.create() && surface.isValid() && ctx.makeCurrent(&surface)) {
        p.contextCreated = true;
        p.glMajor = ctx.format().majorVersion();
        p.glMinor = ctx.format().minorVersion();
        QOpenGLFunctions* f = ctx.functions();
        if (const GLubyte* r = f->glGetString(GL_RENDERER)) p.renderer = reinterpret_cast<const char*>(r);
        if (const GLubyte* v = f->glGetString(GL_VENDOR)) p.vendor = reinterpret_cast<const char*>(v);
        ctx.doneCurrent();
    }
#endif
    cached = p;
    have = true;
    return p;
}

QString describeProbe(const RenderProbe& p) {
    if (!p.moduleAvailable) return QStringLiteral("built without the Qt OpenGL widgets module; remote session %1").arg(p.remoteSession ? "yes" : "no");
    if (!p.contextCreated) return QStringLiteral("no OpenGL context could be created; remote session %1").arg(p.remoteSession ? "yes" : "no");
    return QStringLiteral("OpenGL %1.%2, renderer %3, vendor %4; remote session %5")
        .arg(p.glMajor)
        .arg(p.glMinor)
        .arg(QString::fromStdString(p.renderer), QString::fromStdString(p.vendor), p.remoteSession ? QStringLiteral("yes") : QStringLiteral("no"));
}

void paintRollFrame(QPainter& painter, const DrawList& list, RenderBackend* tee) { paintDrawList(painter, list, tee); }

#if defined(MG_HAVE_QT_OPENGL)
RollGlSurface::RollGlSurface(LayeredRollWidget* roll) : QOpenGLWidget(roll), roll_(roll) {
    setObjectName(QStringLiteral("layeredRollGlSurface"));
    setAttribute(Qt::WA_TransparentForMouseEvents);  // input always goes to the roll: one hit-test path
    setFocusPolicy(Qt::NoFocus);
    setAccessibleName(tr("Piano roll drawing surface"));
}

void RollGlSurface::initializeGL() {
    QOpenGLContext* c = context();
    if (!c || !c->isValid()) {
        failed_ = true;
        emit contextLost();
        return;
    }
    connect(c, &QOpenGLContext::aboutToBeDestroyed, this, [this] {
        if (isVisible()) emit contextLost();
    });
}

void RollGlSurface::paintGL() {
    if (failed_ || !roll_) return;
    QPainter p(this);
    paintRollFrame(p, roll_->currentDrawList());
    ++frames_;
}
#endif

}  // namespace mg::gui
