#pragma once
// MG-2554 MIDI loopback check (Qt-free): the test notes, the matching of what came back to what was sent, and the
// report. The Qt side (qt::MidiLoopbackCheck) only schedules sends and collects arrivals on one clock.
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace mg::midi::loopback {

inline constexpr int kDefaultNotes = 64;
inline constexpr int kMaxNotes = 256;
inline constexpr int kSpacingMs = 10;
inline constexpr int kSettleMs = 500;
inline constexpr int kLateMs = 20;
inline constexpr int kChannel = 15;  // MIDI channel 16

// One test note-on as sent. Note n has pitch n mod 128 and velocity 1 + n div 128 on channel 16.
struct Probe {
    int index = 0;
    std::uint32_t packed = 0;
    std::int64_t sentMs = 0;
};
// One message the input delivered, with its handling time on the check's clock.
struct Arrival {
    std::uint32_t packed = 0;
    std::int64_t atMs = 0;
};
enum class Verdict { Ok, Slow, Failed };
struct Report {
    std::string output, input;
    int sent = 0, received = 0, lost = 0, reordered = 0, late = 0, duplicates = 0, other = 0;
    std::optional<int> p95DelayMs;  // nearest rank over the delays of received notes, whole ms (rounded up)
    bool stopped = false;           // ended early by a device loss
    std::string stopReason;
    Verdict verdict = Verdict::Failed;
};

std::uint32_t probeNoteOn(int index);
std::uint32_t probeNoteOff(int index);
// The probe index of a note-on (velocity > 0) on channel 16 within 0..count-1, else -1.
int probeIndexOf(std::uint32_t packed, int count);
// Matches arrivals to probes. Only note-ons of the probes count; note-offs on channel 16 for a probe pitch are ignored;
// everything else is "other". A probe is received at its first arrival; a later copy is a duplicate. A received probe
// is reordered when a probe with a higher index was received before it. Late = delay over kLateMs.
Report matchLoopback(const std::vector<Probe>& probes, const std::vector<Arrival>& arrivals, std::string output,
                     std::string input, bool stopped = false, std::string stopReason = {});
const char* verdictText(Verdict v);  // "loopback OK", "loopback SLOW", "loopback FAILED"
std::string reportText(const Report& r);

}  // namespace mg::midi::loopback
