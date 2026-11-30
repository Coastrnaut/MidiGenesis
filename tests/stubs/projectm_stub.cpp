// MG-296 test-only stand-in for libprojectM: exports the libprojectM 4.x C entry points used by the driver
// with trivial bodies (no OpenGL), plus mgstub_stats for assertions. Built as projectm_stub.dll and, with
// MG_STUB_INCOMPLETE, as projectm_stub_incomplete.dll (no projectm_opengl_render_frame). Never shipped and never
// reported as projectM.
#include <cstddef>
#include <cstring>

#define MGSTUB_EXPORT extern "C" __declspec(dllexport)

namespace {
int g_handle = 0;
struct Stats {
    int created, destroyed, renders, presetLoads, locked;
    unsigned long long samples;
    std::size_t width, height;
} g{};
}  // namespace

MGSTUB_EXPORT void* projectm_create() { ++g.created; return &g_handle; }
MGSTUB_EXPORT void projectm_destroy(void*) { ++g.destroyed; }
MGSTUB_EXPORT void projectm_set_window_size(void*, std::size_t w, std::size_t h) { g.width = w; g.height = h; }
MGSTUB_EXPORT void projectm_pcm_add_float(void*, const float*, unsigned int count, int) { g.samples += count; }
MGSTUB_EXPORT void projectm_load_preset_file(void*, const char*, bool) { ++g.presetLoads; }
MGSTUB_EXPORT void projectm_set_preset_locked(void*, bool lock) { if (lock) ++g.locked; }
#ifndef MG_STUB_INCOMPLETE
MGSTUB_EXPORT void projectm_opengl_render_frame(void*) { ++g.renders; }
#endif
MGSTUB_EXPORT void projectm_get_version_components(int* a, int* b, int* c) { *a = 0; *b = 0; *c = 296; }
MGSTUB_EXPORT unsigned int projectm_pcm_get_max_samples() { return 576; }

// out[0..5] = created, destroyed, renders, presetLoads, locked, samples; out[6..7] = width, height.
MGSTUB_EXPORT void mgstub_stats(unsigned long long* out) {
    out[0] = static_cast<unsigned long long>(g.created);
    out[1] = static_cast<unsigned long long>(g.destroyed);
    out[2] = static_cast<unsigned long long>(g.renders);
    out[3] = static_cast<unsigned long long>(g.presetLoads);
    out[4] = static_cast<unsigned long long>(g.locked);
    out[5] = g.samples;
    out[6] = g.width;
    out[7] = g.height;
}
