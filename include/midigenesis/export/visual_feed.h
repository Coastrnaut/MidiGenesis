#pragma once
// Visualiser feed (MG-296). Pure C++20, no Qt, no network and no library loading: a versioned per-frame feed
// derived from an MG-131 audiovisual package, plus a projectM driver that talks to libprojectM only through a
// table of C entry points supplied by the caller (a runtime loader outside mg_core, or a test stub).
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/export/audio.h"

namespace mg::exporter {

inline constexpr const char* kVisualFeedSchema = "midigenesis.visual-feed";
inline constexpr int kVisualFeedVersion = 1;
inline constexpr const char* kVisualFeedFile = "visual_feed.json";
inline constexpr int kFeedMinFps = 1;
inline constexpr int kFeedMaxFps = 240;
inline constexpr int kFeedMinRate = 8000;
inline constexpr int kFeedMaxRate = 192000;

struct FeedAudio {
    std::string file = "preview.wav";
    std::string sha256;
    int sampleRate = 44100;
    int channels = 2;
    std::size_t samples = 0;  // per channel
};

// Frame clock: start(f) = floor(f * sampleRate / fps); frames = smallest F with start(F) >= samples.
std::size_t feedFrameStart(std::size_t frame, int sampleRate, int fps);
std::size_t feedFrameCount(std::size_t samples, int sampleRate, int fps);
// Cue mapping: sample = round(seconds * sampleRate) (half away from zero) clamped to [0, samples - 1];
// frame = floor(((sample + 1) * fps - 1) / sampleRate), i.e. the frame f with start(f) <= sample < start(f + 1).
std::size_t feedCueSample(double seconds, int sampleRate, std::size_t samples);
std::size_t feedCueFrame(std::size_t sample, int sampleRate, int fps);

// Builds the feed from a validated midigenesis.visual-events v1 document.
Result<Json> visualFeed(const Json& visualEvents, const FeedAudio& audio, const std::string& eventsSha256, int fps);

struct VisualFeedSummary {
    int fps = 0;
    int sampleRate = 0;
    int channels = 0;
    std::size_t samples = 0;
    std::size_t frames = 0;
    std::size_t sectionCues = 0;
    std::size_t beatCues = 0;
};
// Schema id, exact version, ranges, frame count, cue ordering and cue/frame consistency.
Result<VisualFeedSummary> validateVisualFeed(const Json& feed);
// Re-hashes the referenced audio and events files in `dir` (feed.hash_mismatch on any difference).
Status verifyVisualFeedFiles(const Json& feed, const std::string& dir);
// Writes <avDir>/visual_feed.json atomically from the package's preview.wav and visual_events.json.
// Refuses an existing feed (feed.exists). Returns the written path.
Result<std::string> exportVisualFeed(const std::string& avDir, int fps = 30);

// 16-bit PCM WAV (RIFF) to float samples in [-1, 1), interleaved.
Result<audio::Buffer> decodeWav16(const std::vector<std::uint8_t>& bytes);

// ---- projectM driver -------------------------------------------------------------------------------------
// C entry points of the libprojectM 4.x public API that the driver uses (projectm_handle is an opaque pointer;
// projectm_channels is a C enum with PROJECTM_STEREO = 2). Every entry is required.
struct ProjectMApi {
    void* (*create)() = nullptr;                                                         // projectm_create
    void (*destroy)(void*) = nullptr;                                                    // projectm_destroy
    void (*setWindowSize)(void*, std::size_t, std::size_t) = nullptr;                    // projectm_set_window_size
    void (*pcmAddFloat)(void*, const float*, unsigned int, int) = nullptr;               // projectm_pcm_add_float
    void (*loadPresetFile)(void*, const char*, bool) = nullptr;                          // projectm_load_preset_file
    void (*setPresetLocked)(void*, bool) = nullptr;                                      // projectm_set_preset_locked
    void (*renderFrame)(void*) = nullptr;                                                // projectm_opengl_render_frame
    void (*getVersionComponents)(int*, int*, int*) = nullptr;                            // projectm_get_version_components
    unsigned int (*pcmGetMaxSamples)() = nullptr;                                        // projectm_pcm_get_max_samples
};
// Names of the entry points (C symbol names) that are null in `api`.
std::vector<std::string> missingProjectMEntryPoints(const ProjectMApi& api);
// C symbol names in ProjectMApi field order.
const std::vector<std::string>& projectMEntryPointNames();

struct DriveOptions {
    std::size_t maxFrames = 0;  // 0 = every frame of the feed
    std::size_t width = 640;
    std::size_t height = 360;
    std::vector<std::string> presets;  // section k uses presets[k mod count]; empty = library default preset
    // Called after each rendered frame (e.g. to read back pixels); an error aborts the run.
    std::function<Status(std::size_t frame)> afterFrame;
};
struct PresetLoad {
    std::size_t frame = 0;
    std::size_t section = 0;
    std::string preset;
};
struct DriveReport {
    std::string version;  // major.minor.patch reported by the library
    std::size_t framesRendered = 0;
    std::size_t samplesSubmitted = 0;  // per channel
    std::vector<PresetLoad> presetLoads;
};
// Drives the library through the feed: for each frame submit exactly that frame's samples, load the section
// preset on the cue frame (last section cue in a frame wins), render, then call afterFrame. Presets are locked so
// the library never switches on its own. The instance is always destroyed. `pcm` is interleaved with the feed's
// channel count and must hold exactly feed.audio.samples frames.
Result<DriveReport> driveProjectM(const ProjectMApi& api, const Json& feed, const std::vector<float>& pcm, const DriveOptions& opt = {});

}  // namespace mg::exporter
