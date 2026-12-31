#pragma once
// MG-3362: does a control move what it promises, and nothing else? Each control of a table is set to several values; for every
// preset and seed a song is made at every value, offline. The target is notes per bar ("busier"); loudness is reported beside it.
// The verdict is given per preset and for the control. Contract: specs/3362-mg-3362-full-review-group-draft-05b/contracts/lab-sweep.md.
// The numbers are fields of this report, not registered metrics (decision 325). Qt-free.
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "midigenesis/core/json.h"
#include "midigenesis/core/result.h"
#include "midigenesis/core/score.h"
#include "midigenesis/generators/song.h"

namespace mg::orch {

struct SweepControl {
    std::string id;
    std::function<void(gen::ComposeRequest&, double)> apply;  // sets the control in a request that has its sections
    int sign = 1;                                             // +1: a higher setting should be busier
};
const std::vector<SweepControl>& shippedSweepControls();  // complexity, energy

struct SweepDesign {
    std::vector<double> settings;
    std::vector<std::uint64_t> seeds;
    std::vector<std::string> presets;
};
// `settings` values spread evenly from 0 to 1 (at least 3) and `seeds` seeds from 20261203 on.
SweepDesign sweepDesign(int settings = 5, int seeds = 8, std::vector<std::string> presets = {"techno", "synthwave", "jazz"});

// What is read from one song.
struct SweepSong {
    double notesPerBar = 0.0;  // all notes divided by the bars; 0 without notes
    std::vector<std::pair<std::string, double>> partVelocity;  // mean velocity of each part with notes
    // The fields that a control must not move, each written out over the whole song: every tempo and metre change with its
    // position, the key with its changes, and the number, labels and bars of the sections.
    std::string tempo, metre, key, sections;
};
SweepSong readSweepSong(const Composition& c);

struct SweepCell {  // one preset and seed
    std::string preset;
    std::uint64_t seed = 0;
    std::vector<std::optional<SweepSong>> songs;  // one per setting; none where no song could be made
    std::string failure;                          // the first reason
    // filled by judgeSweep
    bool available = false;                       // a song at every setting
    std::optional<double> rho;                    // 0 when the target is the same at every setting; none when unavailable
    std::vector<std::optional<double>> loudness;  // per setting; none when no part has notes at every setting
};

struct SweepMoved {
    std::string field, preset;
    std::uint64_t seed = 0;
    std::vector<double> settings;  // where the field differs from the first song of the cell
};

// off_target, undetermined, inert, reversed, weak or responsive: the first that holds, in this order.
struct PresetVerdict {
    std::string preset, verdict;
    int cells = 0, available = 0;
    std::optional<double> medianRho;
};
struct ControlVerdict {
    std::string id, verdict;
    std::vector<std::string> namedPresets;  // the presets with this verdict; empty when responsive
    std::vector<PresetVerdict> presets;
    std::vector<SweepCell> cells;
    std::vector<SweepMoved> moved;
};
inline constexpr double kResponsiveRho = 0.8;
ControlVerdict judgeSweep(const std::string& id, int sign, const SweepDesign& design, std::vector<SweepCell> cells);

struct SweepReport {
    SweepDesign design;
    std::vector<ControlVerdict> controls;
    bool pass() const;  // every control is responsive
};
SweepReport sweepControls(const std::vector<SweepControl>& controls, const SweepDesign& design);
Json toJson(const SweepReport& r);  // mg.lab.sweep/1, with a line per control in `text`

}  // namespace mg::orch
