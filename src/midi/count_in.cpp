// MG-1573: count-in plan (see count_in.h).
#include "midigenesis/midi/count_in.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace mg::midi::countin {

Result<CountInPlan> countInPlan(const Composition& song, Tick recordTick, const CountInSettings& settings) {
    if (settings.bars < 0 || settings.bars > 2)
        return Result<CountInPlan>::fail("record.count_in", "the count-in is 0, 1 or 2 bars");
    CountInPlan plan;
    plan.bars = settings.bars;
    plan.click.title = "Count-in";
    const TimeMap& map = song.timeMap;
    const Tick at = recordTick < 0 ? 0 : recordTick;
    const MeterChange meter = map.meterAtBar(map.tickToBar(at).bar);
    TimeMap local(map.ppq());
    local.setTempoMicros(0, map.microsAt(at));
    local.setMeter(0, meter.numerator, meter.denominator);
    plan.click.timeMap = local;
    if (settings.bars == 0) return plan;
    Track t;
    t.id = plan.click.allocateId();
    t.name = "Count-in";
    t.channel = kChannel;
    t.role = TrackRole::Other;
    const Tick beat = local.ticksPerBeat(0);
    const Tick bar = local.ticksPerBar(0);
    const Tick eighth = map.ppq() / 2;
    for (int b = 0; b < settings.bars; ++b) {
        for (int k = 0; k < meter.numerator; ++k) {
            const Tick on = b * bar + k * beat;
            t.notes.push_back({plan.click.allocateId(), on, std::max<Tick>(1, beat / 2), k == 0 ? kAccentPitch : kClickPitch, k == 0 ? 100 : 80});
            ++plan.beats;
        }
        if (settings.drums) {
            t.notes.push_back({plan.click.allocateId(), b * bar, std::max<Tick>(1, beat / 2), kKickPitch, 100});
            for (Tick h = 0; h < bar; h += eighth) t.notes.push_back({plan.click.allocateId(), b * bar + h, std::max<Tick>(1, eighth / 2), kHatPitch, 70});
        }
    }
    t.sortEvents();
    plan.click.tracks.push_back(std::move(t));
    plan.lengthMs = static_cast<std::int64_t>(std::llround(local.tickToSeconds(settings.bars * bar) * 1000.0));
    return plan;
}

std::string countInText(const CountInSettings& settings) {
    if (settings.bars <= 0) return "No count-in";
    std::string s = "Count-in: " + std::to_string(settings.bars) + (settings.bars == 1 ? " bar" : " bars");
    if (settings.drums) s += ", with drums";
    return s;
}

}  // namespace mg::midi::countin
