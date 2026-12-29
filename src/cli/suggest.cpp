// Read-only paired diagnostics. Never synthesize a candidate or infer loudness from note velocity.
#include "midigenesis/analysis/chart_analysis.h"
#include "midigenesis/analysis/localization.h"
#include "midigenesis/analysis/section_trajectory.h"
#include "midigenesis/analysis/analysis.h"
#include "midigenesis/analysis/listening_draw.h"
#include "midigenesis/core/fs.h"
#include "midigenesis/core/output_files.h"
#include "midigenesis/core/paths.h"
#include "midigenesis/core/project.h"
#include "midigenesis/mgl/chart_writer.h"
#include "midigenesis/mgl/chart_check.h"
#include "midigenesis/midi/smf.h"
#include "midigenesis/midi/song_open.h"
#include "midigenesis/theory/opened_song.h"
#include "suggest_explain.h"
#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <tuple>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#include <filesystem>

using namespace mg;

// Identify the running image independently of the directory chosen by a caller.
Json reviewReader(const chart::ChartDocument& doc) {
    std::string path;
#if defined(_WIN32)
    wchar_t buf[32768];
    const DWORD length=GetModuleFileNameW(nullptr,buf,32768);
    if (length>0 && length<32768) {
        const auto utf8=std::filesystem::path(std::wstring(buf,length)).u8string();
        path.assign(reinterpret_cast<const char*>(utf8.data()),utf8.size());
    }
#elif defined(__linux__)
    path="/proc/self/exe";
#elif defined(__APPLE__)
    std::uint32_t length=0;
    _NSGetExecutablePath(nullptr,&length);
    std::vector<char> buf(length);
    if (length && !_NSGetExecutablePath(buf.data(),&length)) path=buf.data();
#endif
    Json result=JsonObject{{"preview","Review35"},{"executable_sha256",Json()},
                           {"minimum_reader",Json()},{"ordered_lanes",Json::array()}};
    if (!path.empty()) {
        const auto digest=sha256File(path);
        if (digest) result["executable_sha256"]=digest->first;
    }
    for (const auto& sec:doc.sections) for (const auto& [code,take]:sec.takes)
        if (!take.wireOrder.empty()) {
            result["ordered_lanes"].push(code);
            result["minimum_reader"]="Review34";
        }
    return result;
}
namespace {
using Options = std::map<std::string,std::string>;
using Numbers = std::map<std::string,double>;
void check(bool ok, const std::string& reason) {
    if (!ok) throw std::runtime_error(reason);
}
std::string get(const Options& o, const std::string& k) {
    return o.contains(k) ? o.at(k) : "";
}
double numeric(const Options& o, const std::string& k, double fallback, double lo, double hi, bool integer=false) {
    if (!o.contains(k)) return fallback;
    const auto v=Json::parse(o.at(k));
    check(v && v->isNumber() && (!integer || v->isInt()) && v->asDouble()>=lo && v->asDouble()<=hi,"Invalid --"+k);
    return v->asDouble();
}
std::string firstDifference(const midi::SmfFile& a, const midi::SmfFile& b) {
    if (a.format!=b.format || a.division!=b.division || a.tracks.size()!=b.tracks.size())
        return "MIDI header, division or track count changed";
    for (std::size_t i=0;i<a.tracks.size();++i) {
        const auto& x=a.tracks[i].events;
        const auto& y=b.tracks[i].events;
        for (std::size_t j=0;j<std::max(x.size(),y.size());++j) {
            if (j<x.size() && j<y.size() && x[j].tick==y[j].tick && x[j].status==y[j].status &&
                x[j].metaType==y[j].metaType && x[j].data==y[j].data) continue;
            const auto& event=j<x.size()?x[j]:y[j];
            return std::string(event.isMeta()?"metadata":"event")+" mismatch at track "+std::to_string(i)+
                " tick "+std::to_string(event.tick);
        }
    }
    return "MIDI bytes differ despite matching decoded events";
}

// Same known-term normalization as chart_review.bounds. Freeing a term gives
// an optimistic ceiling, never a prediction. Enumerate inclusion-minimal sets.
Json bounds(const Numbers& values, const analysis::WeightProfile& profile, double score, double coverage, double goal) {
    double known=0,total=0;
    for (const auto& [id,w]:profile.weights) if (w>0) {
        total+=w;
        if (values.contains(id)) known+=w;
    }
    check(known>0 && std::abs(known/total-coverage)<1e-9,"Weight coverage mismatch");
    Numbers gaps,free;
    double observed=0;
    Json metrics=Json::object();
    for (const auto& [id,w]:profile.weights) if (w>0 && values.contains(id)) {
        const double x=values.at(id), fraction=w/known;
        const bool targeted=profile.targets.contains(id);
        const double fit=targeted?1-std::abs(x-profile.targets.at(id)):x;
        observed+=fit*fraction;
        metrics[id]=JsonObject{{"value",x},{"weight",fraction},{"contribution",fit*fraction}};
        if (id.starts_with("melody.") || id=="arrangement.role_separation") gaps[id]=(1-fit)*fraction;
        else if (!targeted) free[id]=fraction;
    }
    check(std::abs(observed-score)<1e-9,"Score terms do not reproduce baseline");
    const double beat=free["rhythm.meter_coherence"],sync=free["rhythm.syncopation"];
    const double absolute=1-(beat+sync-std::max(beat+.25*sync,.9*sync))-free["expression.velocity_range"]/127;
    double fixed=absolute;
    Json blockers=Json::object();
    std::vector<std::string> terms;
    for (const auto& [id,gap]:gaps) {
        fixed-=gap;
        if (gap>0) terms.push_back(id);
        if (absolute-gap<=goal) blockers[id]=absolute-gap;
    }
    check(fixed+1e-9>=score && terms.size()<=16,"Unverified joint bound");
    Json sets=Json::array();
    for (unsigned mask=0;mask<(1u<<terms.size());++mask) {
        double bound=fixed, smallest=2;
        Json ids=Json::array();
        for (std::size_t i=0;i<terms.size();++i) if (mask & (1u<<i)) {
            const double gap=gaps.at(terms[i]);
            smallest=std::min(smallest,gap);
            bound+=gap;
            ids.push(terms[i]);
        }
        if (bound>goal && bound-smallest<=goal) sets.push(JsonObject{{"terms",ids},{"ceiling",bound}});
    }
    return JsonObject{{"score",score},{"coverage",coverage},{"terms",metrics},{"joint_upper_bound",fixed},
        {"blocked_if_held_alone",blockers},{"minimal_relaxations",sets},{"above_goal",score>goal},
        {"known_count",static_cast<int>(values.size())}};
}

// For this measured profile, timing fixes five units of weight. With one
// non-step (the required leap), any four-interval window including it is
// unique. With two or more, the step share alone loses at least 2/(N-1).
Json timingCeiling(const Numbers& values,const analysis::WeightProfile& profile,
                   int onsets,double goal,int forced=0) {
    const Numbers required={{"rhythm.meter_coherence",1},{"rhythm.syncopation",2},
        {"expression.microtiming",2},{"expression.velocity_range",1},{"melody.motif_recurrence",2},
        {"melody.stepwise_ratio",1},{"arrangement.role_separation",1},{"harmony.scale_alignment",2},
        {"harmony.chromaticism",1}};
    Numbers active;
    for (const auto& [id,w]:profile.weights)
        if (w>0 && values.contains(id)) active[id]=w;
    const auto unknown=[](const char* why) {
        return Json(JsonObject{{"status","unavailable"},{"reason",why}});
    };
    if (onsets<5 || !values.contains("melody.leap_recovery"))
        return unknown("Requires five top attacks and known chart leap recovery");
    const double unit=active.contains("melody.stepwise_ratio")?active.at("melody.stepwise_ratio"):0;
    if (unit<=0 || active.size()!=required.size()) return unknown("Requires the measured 13-weight chart contract");
    for (const auto& [id,weight]:required)
        if (!active.contains(id) || std::abs(active.at(id)/unit-weight)>1e-10)
            return unknown("Requires the measured 13-weight chart contract");
    for (const auto& term:active)
        if (profile.targets.contains(term.first)) return unknown("Targeted terms unsupported");
    const double velocity=127*values.at("expression.velocity_range");
    const int span=static_cast<int>(std::round(velocity));
    if (span<0 || span>126 || std::abs(velocity-span)>1e-8) return unknown("Unverified velocity span");
    const double fixed=values.at("rhythm.meter_coherence")+2*values.at("rhythm.syncopation")+
                       2*values.at("expression.microtiming");
    const double loss=static_cast<double>(std::max(2,forced))/(onsets-1);
    const auto ceiling=[&](int v) {return (fixed+7-loss+v/127.0)/13;};
    int minimum=0;
    while (minimum<=126 && ceiling(minimum)<=goal) ++minimum;
    Json result=JsonObject{{"status","conditional"},{"onsets",onsets},{"goal",goal},
        {"forced_nonsteps",forced},{"fixed_timing_sum",fixed},{"minimum_joint_loss",loss},{"observed_span",span},
        {"at_observed_span",ceiling(span)},{"at_span_119",ceiling(119)},{"at_max_span",ceiling(126)},
        {"minimum_span_for_strict_gain",Json()},{"maximum_p5",Json()},{"requires_p5_at_most_8",Json()},
        {"assumptions","Same attack ticks, meter, pitched population, pinned lead and known terms including leap recovery. Optimistic chart bound only. Velocity cannot establish audibility."}};
    if (minimum<=126) {
        result["minimum_span_for_strict_gain"]=minimum;
        result["maximum_p5"]=127-minimum;
        result["requires_p5_at_most_8"]=127-minimum<=8;
    }
    return result;
}

struct Hit {
    const Note* n;
    int lane,section,bar;
    Tick end() const { return n->start+n->duration; }
};
struct Pair { Hit a,b; Tick overlap; };


Json controllers(const Track& track,Tick at) {
    Json state=Json::object(),next=Json::object();
    for (const auto& c:track.controls) {
        const auto key=c.type==ControlType::PitchBend?"bend":
            c.type==ControlType::ControlChange && (c.a==7 || c.a==11 || c.a==64) ? std::to_string(c.a):"";
        if (key.empty()) continue;
        if (c.tick<=at) state[key]=c.b;
        else if (!next.contains(key)) next[key]=JsonObject{{"ticks",c.tick-at},{"value",c.b}};
    }
    return JsonObject{{"state",state},{"next",next},{"same_tick","Includes all controls at this tick. Playback order unverified."}};
}

// Review records carry previously measured observations only. Matching a pair
// does not establish that the kit, locks or analyzer version still match.
Json summarize(const std::string& path,const Json& current) {
    auto bytes=midi::readFileBytes(path,32*1024*1024);
    check(bytes.ok(),"Unreadable or oversized review record");
    const auto parsed=Json::parse(std::string(bytes->begin(),bytes->end()));
    check(parsed && parsed->isObject(),"Expected saved review JSON");
    const auto& h=parsed.value();
    check(h["results"].isArray() && h["results"].size()<=256 && h["baseline"].isObject(),"Expected bounded review results");
    bool same=h["source_sha256"].asString()==current["source_sha256"].asString() &&
        h["baseline"]["midi_sha256"].asString()==current["midi_sha256"].asString() &&
        h["lead"].asString()==current["lead"].asString() && h["weights"].asString()==current["weights"].asString() &&
        h["dialect"].asString()==current["dialect"].asString();
    std::set<std::string> hashes;
    std::set<std::pair<double,double>> scores;
    Json observations=Json::array(),audio=Json::array();
    int processed=0,findings=0;
    for (const auto& r:h["results"].asArray()) {
        const auto& s=r["scores"];
        if (s["chart"].isNumber() && s["midi"].isNumber()) {
            ++processed;
            scores.emplace(s["chart"].asDouble(),s["midi"].asDouble());
            if (s["midi_sha256"].isString()) hashes.insert(s["midi_sha256"].asString());
        }
        Json change=Json::object();
        for (auto side:{"chart","midi"}) {
            const auto& coverage=r["coverage_changes"][side];
            if (coverage["lost"].size() || coverage["gained"].size()) change[side]=coverage;
        }
        if (!change.size() && r["status"].asString()=="measurement coverage changed")
            change["unresolved"]="Prior record lacks metric IDs. Do not infer from headline coverage.";
        if (!change.size() && !r["interaction"].isObject() && !r["remove_group"].size()) continue;
        ++findings;
        if (observations.size()>=6) continue;
        Json groups=Json::array();
        for (const auto& item:r["remove_group"].asArray()) {
            if (groups.size()==8) break;
            groups.push(JsonObject{{"by",item["by"]},{"indices",item["indices"]},{"effect",item["gain_with_change"]}});
        }
        observations.push(JsonObject{{"groups",groups},{"index",r["index"]},{"coverage_changes",change},{"net",r["delta"]},
            {"interaction",r["interaction"]},{"groups_checked",static_cast<std::int64_t>(r["remove_group"].size())}});
    }
    for (const auto& a:h["audio"].asArray()) {
        if (audio.size()>=3) break;
        if (a["status"].asString()=="measured") audio.push(JsonObject{{"start",a["start"]},{"seconds",a["seconds"]},
            {"flags",a["flags"]},{"masking",a["masking"]},{"index",a["index"]}});
    }
    return JsonObject{{"record_sha256",sha256Hex(bytes.value())},{"same_pair_and_profile",same},
        {"status","Historical only. Neither audio nor analyzer dependencies reverified."},{"scored",processed},
        {"distinct_midi",static_cast<std::int64_t>(hashes.size())},{"score_pairs",static_cast<std::int64_t>(scores.size())},{"observations",observations},
        {"omitted",findings-static_cast<int>(observations.size())},{"prior_audio",audio}};
}

// A scope is immutable for the lifetime of one verified Suggest request.
// Keep only note rows and identity data, never a cache across sources.
struct ScopeIndex {
    const std::string& source;
    const std::string& dialect;
    std::map<std::pair<std::string,std::int64_t>,Json> entries{};
    int hits=0;

    const Json& read(const std::string& lane,std::int64_t section) {
        const auto key=std::make_pair(lane,section);
        if (const auto it=entries.find(key);it!=entries.end()) {
            ++hits;
            return it->second;
        }
        const auto part=chart::extractChart(JsonObject{{"source",source},{"dialect",dialect},{"section",section},
            {"lane",lane},{"boundary_policy","preserve"}});
        Json row=Json::object();
        if (!part) row["error"]=part.error().message;
        else {
            const auto& request=part.value()["request"];
            row["scope_sha256"]=request["scope_sha256"];
            row["notes"]=request["notes"];
            row["begin_tick"]=part.value()["begin_tick"];
        }
        return entries.emplace(key,std::move(row)).first->second;
    }
};

void patchStatus(Json& row,const Note& n,const chart::LaneInfo& lane,
                 const std::string& dialect,const Json& plan) {
    row["probe_status"]="unmeasured";
    const auto& patch=plan["patches"][lane.code];
    const auto& current=plan["kit"][lane.code];
    if (patch.isObject()) {
        const auto& identity=patch["calibration"];
        bool match=identity.isObject() && current.isObject() && patch["lane"].asString()==lane.code &&
            patch["dialect"].asString()==dialect && identity["offset"].isInt() &&
            std::abs(identity["offset"].asDouble())<=127;
        for (const auto* k:{"kit","plugin_state","articulation","offset","gain_db","id","date"})
            if (identity[k].isNull() || identity[k].dump()!=current[k].dump()) match=false;
        if (match) {
            const int key=n.pitch+static_cast<int>(identity["offset"].asInt());
            row["trigger_key"]=key;
            row["calibration_id"]=identity["id"];
            auto contains=[&](const Json& keys) {
                for (const auto& k:keys.asArray()) if (k.isInt() && k.asInt()==key) return true;
                return false;
            };
            const bool blocked=key<0 || key>127 || contains(patch["blocked_keys"]) ||
                (patch.contains("allowed_keys") && !contains(patch["allowed_keys"]));
            row["patch_key"]=blocked?"blocked by supplied calibration":
                (patch.contains("allowed_keys")?"listed":"unverified");
            int matches=0;
            double db=0;
            for (const auto& band:patch["velocity_bands"].asArray()) {
                if (band["key"].asInt(-1)==key && band["low"].isInt() && band["high"].isInt() &&
                    band["low"].asInt()<=n.velocity && n.velocity<=band["high"].asInt() && band["db"].isNumber()) {
                    ++matches;
                    db=band["db"].asDouble();
                }
            }
            if (blocked) row["probe_status"]="blocked";
            else if (matches>1) row["probe_status"]="ambiguous";
            if (matches==1 && patch["floor_db"].isNumber()) {
                if (!blocked) row["probe_status"]=db<patch["floor_db"].asDouble()?"below_floor":"measured";
                row["probe_db"]=db;
                row["probe_below_floor"]=db<patch["floor_db"].asDouble();
            }
        } else row["patch_key"]="unverified calibration";
    }
}

Json identify(const Hit& h, const Composition& score, const chart::DialectInfo& info,
              ScopeIndex& index, const std::string& dialect, const Json& plan) {
    const auto& lane=info.lanes.at(h.lane);
    const auto& sec=score.sections.at(h.section);
    const auto& n=*h.n;
    Json row=JsonObject{{"lane",lane.code},{"track",lane.trackName},{"section",h.section+1},{"label",sec.label},
        {"bar",h.bar+1},{"local_bar",h.bar-sec.startBar+1},{"tick",n.start},{"release",h.end()},
        {"seconds",score.timeMap.tickToSeconds(n.start)},{"release_seconds",score.timeMap.tickToSeconds(h.end())},
        {"pitch",n.pitch},{"velocity",n.velocity},{"duration",n.duration},{"source_ref",n.motifId},
        {"locked",true},{"index",Json()},{"event_id",Json()}};
    const auto& track=score.tracks.at(h.lane);
    row["attack_controls"]=controllers(track,n.start);
    row["release_controls"]=controllers(track,h.end());
    row["audibility"]="unverified";
    for (const auto& next:track.notes) if (next.start>n.start) {
        row["next_attack_tick"]=next.start;
        row["release_gap_ticks"]=next.start-h.end();
        row["release_gap_ms"]=1000*(score.timeMap.tickToSeconds(next.start)-score.timeMap.tickToSeconds(h.end()));
        break;
    }
    patchStatus(row,n,lane,dialect,plan);
    const auto& req=index.read(lane.code,h.section+1);
    if (req.contains("error")) { row["reason"]=req["error"]; return row; }
    const auto hash=req["scope_sha256"].asString();
    row["scope_sha256"]=hash;
    int i=0;
    for (const auto& note:req["notes"].asArray()) {
        ++i;
        if (note["start"].asInt()+req["begin_tick"].asInt()!=n.start ||
            note["duration"].asInt()!=n.duration || note["pitch"].asInt()!=n.pitch || note["velocity"].asInt()!=n.velocity) continue;
        const auto id=sha256Hex(Json(JsonArray{hash,i,note}).dump());
        Json fields=Json::array();
        for (const auto& f:plan["all_lanes"].asArray()) fields.push(f);
        for (const auto& lock:plan["locks"].asArray()) {
            if (lock["section"].asInt()!=h.section+1 || lock["lane"].asString()!=lane.code) continue;
            if (lock["index"].asInt()!=i && lock["id"].asString()!=id) continue;
            if (!lock.contains("fields")) fields.push("all");
            else for (const auto& f:lock["fields"].asArray()) fields.push(f);
        }
        row["event_id"]=id; row["index"]=i; row["locked_fields"]=fields; row["locked"]=fields.size()!=0;
        return row;
    }
    row["reason"]="Crosses section boundary. Preserve the complete event.";
    return row;
}

// Resolve every lock against the original preserve-mode extraction before ranking.
bool locksField(const Json& fields,const std::string& name) {
    for (const auto& f:fields.asArray()) if (f.asString()==name) return true;
    return false;
}
Json protections(const Options& o, ScopeIndex& index,
                 const std::string& lead,std::set<std::pair<Tick,int>>& pinned) {
    if (!o.contains("plan")) return Json::object();
    const auto bytes=midi::readFileBytes(o.at("plan"),262144);
    check(bytes.ok(),"Cannot read protection plan");
    const auto parsed=Json::parse(std::string(bytes->begin(),bytes->end()));
    check(parsed && parsed->isObject(),"Expected protection object");
    const Json& plan=parsed.value();
    auto validate=[](const Json& fields) {
        static const std::set<std::string> allowed{"pitch","velocity","duration","start","release"};
        check(fields.isArray(),"Expected field array");
        for (const auto& f:fields.asArray()) check(allowed.contains(f.asString()),"Unknown protection field");
    };
    for (const auto& [key,v]:plan.asObject()) {
        if (key=="all_lanes") validate(v);
        else if (key=="kit" || key=="patches") check(v.isObject(),"Expected inline lane map");
        else if (key=="locks") check(v.isArray() && v.size()<=128,"Expected at most 128 locks");
        else throw std::runtime_error("Unsupported Suggest plan field "+Json(key).dump()+
            ". Accepted fields are locks, all_lanes, kit and patches. Keep the complete plan for Review.");
    }
    for (const auto& lock:plan["locks"].asArray()) {
        check(lock.isObject() && lock["section"].isInt() && lock["lane"].isString(),"Invalid lock scope");
        for (const auto& [k,v]:lock.asObject())
            check(k=="section" || k=="lane" || k=="fields" || k=="index" || k=="id","Unsupported lock field");
        if (lock.contains("fields")) validate(lock["fields"]);
        if (lock.contains("index")) check(lock["index"].isInt(),"Expected lock index");
        const auto& r=index.read(lock["lane"].asString(),lock["section"].asInt());
        check(!r.contains("error"),"Unresolved lock scope");
        int i=0,matches=0;
        for (const auto& note:r["notes"].asArray()) {
            ++i;
            if (lock.contains("index") && lock["index"].asInt()!=i) continue;
            if (lock.contains("id") && sha256Hex(Json(JsonArray{r["scope_sha256"],i,note}).dump())!=lock["id"].asString()) continue;
            if (lock.contains("index") || lock.contains("id")) {
                ++matches;
                if (lock["lane"].asString()==lead &&
                    (!lock.contains("fields") || locksField(lock["fields"],"pitch")))
                    pinned.emplace(r["begin_tick"].asInt()+note["start"].asInt(),
                                   static_cast<int>(note["pitch"].asInt()));
            }
        }
        check(matches==1,"Unknown or stale locked event");
    }
    return plan;
}

// Same upper middle order statistic as analysis.cpp. Count how far this
// bar alone can move the median with every out-of-bar attack held fixed.
Json medianReach(const Composition& c,Tick begin,Tick end) {
    Json tracks=Json::array();
    for (const auto& t:c.tracks) {
        if (t.role==TrackRole::Drums || t.role==TrackRole::Percussion || t.notes.empty()) continue;
        std::vector<int> outside,all;
        for (const auto& n:t.notes) {
            all.push_back(n.pitch);
            if (n.start<begin || n.start>=end) outside.push_back(n.pitch);
        }
        const auto count=all.size()-outside.size(),k=all.size()/2;
        if (!count) continue;
        std::stable_sort(outside.begin(),outside.end());
        std::stable_sort(all.begin(),all.end());
        const int lo=k<count ? 0 : outside.at(k-count);
        const int hi=k>=outside.size() ? 127 : outside.at(k);
        tracks.push(JsonObject{{"track",t.name},{"onsets",static_cast<std::int64_t>(count)},{"total",static_cast<std::int64_t>(all.size())},{"median",all[k]},
             {"lower_bound",lo},{"upper_bound",hi},{"fixed_even_if_unlocked",lo==hi}});
    }
    return JsonObject{{"tracks",tracks},{"assumption","Out-of-bar onsets fixed. Optimistic before locks and patch limits. A movable median need not improve separation."}};
}

Json local(Composition score, const Track& track, bool chartView, const std::string& metric) {
    if (metric.starts_with("melody.")) {
        score.tracks={track};
        auto& t=score.tracks.front();
        t.role=TrackRole::Lead;
        if (chartView) {
            std::map<Tick,Note> top;
            for (const auto& n:t.notes) if (!top.contains(n.start) || n.pitch>top[n.start].pitch) top[n.start]=n;
            t.notes.clear();
            for (const auto& entry:top) t.notes.push_back(entry.second);
        }
    }
    analysis::LocalizationOptions opts;
    opts.kinds={analysis::SliceKind::Bar};
    const auto result=analysis::localizeMetric(score,metric,opts);
    if (!result) return JsonObject{{"unavailable",result.error().message}};
    Json rows=Json::array();
    for (const auto& flag:result->flagged) {
        if (rows.size()>=3) break;
        const auto& s=result->slices.at(flag.slice);
        Json row=JsonObject{{"tick",s.startTick},{"bar",s.startBar+1},{"value",s.value},
            {"deviation",s.deviation},{"confidence",flag.confidence}};
        if (metric=="arrangement.role_separation") row["global_median_reach"]=medianReach(score,s.startTick,s.endTick);
        rows.push(row);
    }
    return JsonObject{{"metric",metric},{"slices",rows},{"bars_examined",static_cast<std::int64_t>(result->slices.size())},
                      {"interpretation","Slice deviation only. Not a causal attribution."}};
}

// A chart and its credited MIDI. With a reference, the rebuilt bytes must equal
// it and the credit comes from it. Without one, the supplied credit is compiled
// and the rebuilt bytes are the credited MIDI.
struct VerifiedPair {
    std::string source,chartHash,midiHash;
    std::vector<std::uint8_t> midi;
    midi::SmfFile smf;
    chart::ExpandOptions options;
    chart::CompileOutput built;
};
VerifiedPair verifyPair(const std::string& source,const std::vector<std::uint8_t>* ref,
                        chart::Dialect d,const std::string& credit) {
    VerifiedPair p;
    p.source=source;
    p.chartHash=sha256Hex(source);
    p.options.credit.clear();
    if (ref) {
        auto smf=midi::readSmf(*ref);
        check(smf && !smf->tracks.empty(),"Invalid reference MIDI");
        p.smf=std::move(smf.value());
        for (const auto& e:p.smf.tracks.front().events) if (!e.tick && e.isMeta() && e.metaType==1) {
            p.options.credit.assign(e.data.begin(),e.data.end()); break;
        }
    } else p.options.credit=credit;
    check(!p.options.credit.empty() && p.options.credit.size()<=4096,"Missing or oversized MIDI credit");
    check(chart::checkChart(source,d).accepted,"Chart check failed");
    auto built=chart::compileChart(source,d,p.options);
    check(built && built->doc.finished && !built->smf.empty(),"Incomplete or invalid chart");
    p.built=std::move(built.value());
    // MG-4253: a drum row filled with rests is named once for each chart of the run, with the chart's SHA-256.
    static std::set<std::string> named;
    if (named.insert(p.chartHash).second)
        for (const auto& row:chart::filledRowWarnings(p.built.doc)) std::cerr<<"warning "<<row<<" (chart "<<p.chartHash.substr(0,12)<<")\n";
    bool withPrograms=false;
    if (ref && p.built.smf!=*ref) {
        // MG-3747: the chart export now writes the chart's SOUND programs by default; such a reference is the same
        // export with one program change per track. It is scored as the program-free export, so scores do not move.
        auto programs=p.options;
        programs.soundPrograms=true;
        const auto again=chart::compileChart(source,d,programs);
        withPrograms=again && again->smf==*ref;
        if (!withPrograms) {
            const auto expected=midi::readSmf(p.built.smf);
            throw std::runtime_error(expected?firstDifference(expected.value(),p.smf):"Invalid chart export");
        }
    }
    if (withPrograms) {
        auto smf=midi::readSmf(p.built.smf);
        check(smf && !smf->tracks.empty(),"Invalid chart export");
        p.smf=std::move(smf.value());
    }
    if (!ref) {
        auto smf=midi::readSmf(p.built.smf);
        check(smf && !smf->tracks.empty(),"Invalid chart export");
        p.smf=std::move(smf.value());
    }
    p.midi=ref?*ref:p.built.smf;
    p.midiHash=sha256Hex(p.midi);
    return p;
}

// The chart reader's known terms and pinned lead, as every Suggest ceiling uses them.
struct ChartTerms {
    Json report;
    Numbers values;
    int onsets=0;
};
ChartTerms chartTerms(const std::string& source,chart::Dialect d,const std::string& weights,const std::string& lead) {
    auto report=chart::analyzeChart(source,d,JsonObject{{"weights",weights},{"lead_lane",lead}});
    if (!report) throw std::runtime_error(report.error().message);
    ChartTerms t;
    t.report=report.value();
    check(t.report["leads"].size()==1 &&
          t.report["leads"].asArray().front()["onsets"].asInt()>=5,"Too few lead onsets");
    t.onsets=static_cast<int>(t.report["leads"].asArray().front()["onsets"].asInt());
    for (const auto& [id,v]:t.report["metrics"].asObject()) if (v.isNumber()) t.values[id]=v.asDouble();
    return t;
}


// MG-3624 (F17): everything a fixed-timing ceiling depends on. The proof holds
// only while every input is unchanged; a changed, missing or unreadable input
// invalidates it, and an invalid or unknown proof never allows pruning.
// Decision 128 allows timing nudges, so fixed starts are an explicit input:
// any moved onset voids this proof (recompute it, or use a nudged bound).
Json boundInputs(const VerifiedPair& p,const ChartTerms& t,const std::string& lead,const std::string& dialect,
                 const std::string& weights,double goal,int forced,const Json& plan,const std::string& reader) {
    const auto score=chart::toComposition(p.built.song,p.built.doc);
    Json meters=Json::array();
    for (const auto& m:score.timeMap.meters()) meters.push(JsonArray{m.bar+1,m.numerator,m.denominator});
    Json velocity=JsonObject{{"p5",Json()},{"p95",Json()},{"span",Json()},{"allowed",JsonArray{0,127}}};
    if (const auto v=analysis::velocityPercentiles(score))
        velocity=JsonObject{{"p5",v->first},{"p95",v->second},{"span",v->second-v->first},{"allowed",JsonArray{0,127}}};
    Json known=Json::array();
    for (const auto& [id,v]:t.values) known.push(id);
    Json timing=JsonObject{{"assumption","fixed starts"}};
    for (const auto* id:{"rhythm.meter_coherence","rhythm.syncopation","expression.microtiming"})
        timing[id]=t.values.contains(id)?Json(t.values.at(id)):Json();
    return JsonObject{{"parent",JsonObject{{"source_sha256",p.chartHash},{"midi_sha256",p.midiHash}}},
        {"scope","whole song"},{"lead",lead},{"dialect",dialect},{"profile",weights},{"require_above",goal},
        {"locks_sha256",sha256Hex(plan.dump())},{"onsets",t.onsets},{"forced_nonsteps",forced},{"timing",timing},
        {"meter",meters},{"velocity",velocity},{"coverage",t.report["composite"]["coverage"]},{"known_terms",known},
        {"reader_sha256",reader.empty()?Json():Json(reader)}};
}
Json boundProof(const Json& inputs) {
    return JsonObject{{"schema","mg.suggest.bound/1"},{"proof_sha256",sha256Hex(inputs.dump())},{"inputs",inputs},
        {"validity","Holds only for these exact inputs: same parent pair, lead, locks, onset population, fixed starts, meter, coverage, known terms, profile and reader. Velocities may vary within the allowed range."},
        {"invalidated_by",JsonArray{"any changed input","a moved onset start (timing nudges, decision 128)",
            "a lost or gained known term","another reader or profile"}}};
}
// Compare a saved proof with the current one. Missing fields are unknown, not equal.
Json proofCheck(const std::string& path,const Json& current,bool conditional) {
    Json result=JsonObject{{"status","unknown"},{"changed",Json::array()},{"missing",Json::array()},{"prune_allowed",false}};
    const auto bytes=midi::readFileBytes(path,32*1024*1024);
    if (!bytes) { result["reason"]="Unreadable saved proof"; return result; }
    const auto parsed=Json::parse(std::string(bytes->begin(),bytes->end()));
    if (!parsed || !parsed->isObject()) { result["reason"]="Unreadable saved proof"; return result; }
    const Json& doc=parsed.value();
    const Json& saved=doc["schema"].asString()=="mg.suggest.bound/1"?doc:doc["fixed_timing"]["proof"];
    if (!saved["inputs"].isObject()) { result["reason"]="No saved proof inputs"; return result; }
    for (const auto& [key,value]:current["inputs"].asObject()) {
        if (!saved["inputs"].contains(key)) result["missing"].push(key);
        else if (saved["inputs"][key].dump()!=value.dump()) result["changed"].push(key);
    }
    for (const auto& [key,value]:saved["inputs"].asObject())
        if (!current["inputs"].contains(key)) result["changed"].push(key);
    if (result["missing"].size()) result["reason"]="Saved proof lacks bound inputs";
    else if (result["changed"].size()) {
        result["status"]="invalidated";
        result["reason"]="Bound inputs changed. Recompute before reuse.";
    } else {
        result["status"]="valid";
        result["prune_allowed"]=conditional;
    }
    result["saved_proof_sha256"]=saved["proof_sha256"];
    return result;
}

Json suggest(const std::string& path, const Options& o) {
    const auto start=std::chrono::steady_clock::now();
    const auto dialect=get(o,"dialect"), weights=get(o,"weights"), lead=get(o,"lead");
    const auto d=chart::dialectFromName(dialect);
    const auto profile=analysis::weightProfileFor(weights);
    check(!o.contains("out"),"--out is accepted only with --batch");
    check(profile || profile.error().code.rfind("range.",0)!=0,"Range profiles unsupported ("+(profile?std::string():profile.error().message)+")");  // MG-3706
    check(d && !lead.empty() && profile && !weights.empty() && o.contains("reference-midi"),
          "Supply --reference-midi, --dialect, --weights and --lead");
    check(!profile || !analysis::bandedProfile(profile.value()),"Banded profiles unsupported");  // MG-3683: bounds assume raw or point-target terms
    const auto& info=chart::dialectInfo(*d);
    const int pin=info.laneIndex(lead), focus=info.laneIndex(get(o,"lane"));
    check(pin>=0 && (!o.contains("lane") || focus>=0),"Unknown lead or focus lane");
    const int bar=static_cast<int>(numeric(o,"bar",0,1,100000,true));
    const auto limit=static_cast<std::size_t>(numeric(o,"limit",3,1,3,true));
    const double goal=numeric(o,"require-above",.90,0,1);
    const auto input=midi::readFileBytes(path,262144);
    const auto ref=midi::readFileBytes(o.at("reference-midi"),32*1024*1024);
    check(input && ref,"Unreadable or oversized input");
    const std::string source(input->begin(),input->end());
    check(!o.contains("source-sha256") || sha256Hex(source)==o.at("source-sha256"),"Stale source SHA-256");
    check(!o.contains("midi-sha256") || sha256Hex(ref.value())==o.at("midi-sha256"),"Stale MIDI SHA-256");
    const auto pair=verifyPair(source,&ref.value(),*d,"");
    const auto& chartHash=pair.chartHash;
    const auto& midiHash=pair.midiHash;
    const auto& options=pair.options;
    const auto* built=&pair.built;
    const auto* smf=&pair.smf;
    std::set<std::pair<Tick,int>> pinned;
    ScopeIndex scopes{source,dialect};
    const Json plan=protections(o,scopes,lead,pinned);
    const auto terms=chartTerms(source,*d,weights,lead);
    const auto* chartReport=&terms.report;
    const auto score=chart::toComposition(built->song,built->doc);
    auto opened=midi::openSong(ref.value(),"reference.mid");
    check(opened.ok(),"Cannot decode reference score");
    auto& imported=opened->song;
    theory::completeOpenedSong(imported,opened->report.tracksWithoutProgram);
    check(pin<static_cast<int>(score.tracks.size()),"Missing chart lead");
    const auto& name=info.lanes.at(pin).trackName;
    const Track* selected=nullptr;
    for (const auto& t:imported.tracks) if (t.name==name) {
        check(!selected,"Ambiguous reference lead"); selected=&t;
    }
    check(selected && !selected->notes.empty() && selected->role!=TrackRole::Drums &&
        selected->role!=TrackRole::Percussion,"Missing pitched reference lead");
    const auto gate=analysis::hardGate(imported,{});
    if (!gate.passed) throw std::runtime_error("Reference hard gate failed (range check "+std::to_string(gate.rangeCheckVersion)+"): "+  // MG-4139
        analysis::gateReasonsJson(imported,gate).dump());
    cli::classSoundLanes(imported,weights);  // MG-3636: analysis only, after the gate judged the MIDI as written
    Composition isolated=imported;
    isolated.tracks={*selected};
    isolated.tracks.front().role=TrackRole::Lead;
    const auto line=analysis::computeMetricsLegacyV1(isolated);
    auto measured=analysis::computeMetricsLegacyV1(imported);
    Numbers mv,cv;
    for (auto& m:measured) {
        if (m.category==analysis::MetricCategory::Melody)
            if (const auto replacement=analysis::findMetric(line,m.id)) m=*replacement;
        if (!m.unknown) mv[m.id]=m.value;
    }
    cv=terms.values;
    const auto mc=analysis::compositeScore(measured,profile.value());
    const auto& cc=(*chartReport)["composite"];
    const auto chartBounds=bounds(cv,profile.value(),cc["value"].asDouble(),cc["coverage"].asDouble(),goal);
    const auto midiBounds=bounds(mv,profile.value(),mc.score,mc.coverage,goal);
    Json out=JsonObject{{"schema","mg.chart.suggest/1"},{"verified",true},{"source_sha256",chartHash},
        {"midi_sha256",midiHash},{"credit",options.credit},{"tracks",static_cast<std::int64_t>(smf->tracks.size())},{"lead",lead},{"track",name},
        {"weights",weights},{"dialect",dialect},{"protections",plan},{"require_above",goal},{"chart",chartBounds},
        {"midi",midiBounds},{"hard_gate",true},
        {"hard_gate_range_check_version",static_cast<std::int64_t>(analysis::kRangeCheckVersion)},  // MG-4139
        {"assumptions","Fixed known terms, coverage, lead and profile. Conditional ceilings are not predictions."}};
    out["reader"]=reviewReader(built->doc);
    if (o.contains("prior")) out["prior"]=summarize(o.at("prior"),out);
    Json tempos=Json::array(),meters=Json::array();
    for (const auto& t:score.timeMap.tempos()) tempos.push(JsonArray{t.tick,static_cast<int>(t.microsPerQuarter)});
    for (const auto& m:score.timeMap.meters()) meters.push(JsonArray{m.bar+1,m.numerator,m.denominator});
    out["tempo_tick_us"]=tempos;
    out["meter_bar_num_den"]=meters;
    for (const auto& [id,v]:cv) out["chart"]["known"][id]=v;
    for (const auto& [id,v]:mv) out["midi"]["known"][id]=v;
    cli::addTermExplanations(out,imported,name,measured,*chartReport);  // F16 (MG-3623)
    bool shared=true;
    for (const auto& [id,v]:chartBounds["terms"].asObject())
        if (!mv.contains(id) || std::abs(v["value"].asDouble()-mv.at(id))>1e-9) shared=false;
    out["shared_terms_match"]=shared;
    out["independent_votes"]=false;
    if (shared) {
        const double slope=cc["coverage"].asDouble()/mc.coverage;
        out["observed_relation"]=JsonObject{{"slope",slope},{"intercept",mc.score-slope*cc["value"].asDouble()}};
    }
    if (bar) out["focused_median_reach"]=medianReach(score,score.timeMap.barToTick(bar-1),score.timeMap.barToTick(bar));
    Json questions=Json::array();
    if (!bar && focus<0 && chartBounds["blocked_if_held_alone"].size()) {
        const auto id=chartBounds["blocked_if_held_alone"].asObject().begin()->first;
        questions.push(JsonObject{{"kind","score constraint"},{"metric",id},
            {"question","Is this fixed measurement intentional? Holding it alone blocks the requested score."},
            {"counterevidence","An intentional gesture can score poorly. The ceiling depends on fixed coverage."},
            {"protect","Preserve the pinned lead, weights and known metrics."},
            {"test","Compare deviations against the same score's median measured bar."},
            {"stop","Stop score sweeps if this term must stay fixed."},
            {"chart",local(score,score.tracks.at(pin),true,id)},{"midi",local(imported,*selected,false,id)}});
    }
    std::vector<Hit> hits;
    std::set<std::pair<int,int>> active;
    std::map<int,std::set<int>> roles;
    const auto& tm=score.timeMap;
    check(!score.sections.empty(),"No sections");
    const auto& last=score.sections.back();
    check(!bar || bar<=last.startBar+last.bars,"Bar outside chart");
    Json names=Json::array();
    for (int i=0;i<static_cast<int>(score.tracks.size());++i) {
        names.push(score.tracks[i].name);
        for (const auto& n:score.tracks[i].notes) {
            const int b=tm.tickToBar(n.start).bar;
            int s=0;
            while (s+1<static_cast<int>(score.sections.size()) && score.sections[s+1].startBar<=b) ++s;
            active.emplace(i,s);
            roles[b].insert(i);
            hits.push_back({&n,i,s,b});
        }
    }
    // Use the entire pinned lane before filtering by bar. A held note is
    // not another attack, and the loudest note need not be the highest.
    std::map<Tick,const Hit*> highest;
    for (const auto& h:hits) if (h.lane==pin) {
        auto& current=highest[h.n->start];
        if (!current || h.n->pitch>current->n->pitch) current=&h;
    }
    std::vector<const Hit*> lineHits;
    for (const auto& entry:highest) lineHits.push_back(entry.second);
    auto neighbor=[](const Hit& h) {
        return Json(JsonObject{{"section",h.section+1},{"tick",h.n->start},{"pitch",h.n->pitch}});
    };
    int moves=0,steps=0,inFocus=0;
    Json gaps=Json::array();
    for (std::size_t i=1;i<lineHits.size();++i) {
        const auto& h=*lineHits[i];
        const auto& prev=*lineHits[i-1];
        const int interval=h.n->pitch-prev.n->pitch;
        if (!interval) continue;
        ++moves;
        if (std::abs(interval)<=2) { ++steps; continue; }
        if (bar && h.bar+1!=bar) continue;
        ++inFocus;
        if (gaps.size()>=8) continue;
        const auto current=identify(h,score,info,scopes,dialect,plan);
        Json item=JsonObject{{"previous",neighbor(prev)},{"incoming",interval},{"next",Json()},{"outgoing",Json()}};
        for (const auto* field:{"lane","section","bar","tick","pitch","index","event_id","locked","locked_fields","reason"})
            if (current.contains(field)) item[field]=current[field];
        if (i+1<lineHits.size()) {
            const auto& next=*lineHits[i+1];
            item["next"]=neighbor(next);
            item["outgoing"]=next.n->pitch-h.n->pitch;
        }
        gaps.push(std::move(item));
    }
    const auto& counts=(*chartReport)["leads"].asArray().front();
    check(counts["moves"].asInt()==moves && counts["onsets"].asInt()==static_cast<std::int64_t>(lineHits.size()) &&
          (!moves || std::abs(counts["stepwise_share"].asDouble()-double(steps)/moves)<1e-9),
          "Pinned lead trace differs from chart observation");
    Json trace=JsonObject{{"chart",Json::object()},{"midi",Json::object()},{"lane",lead},{"steps",steps},{"moves",moves},{"share",counts["stepwise_share"]},
        {"in_focus",inFocus},{"omitted",inFocus-static_cast<int>(gaps.size())},{"moves_over_two",gaps}};
    for (const auto* term:{"melody.stepwise_ratio","melody.leap_recovery","melody.motif_recurrence"}) {
        trace["chart"][term]=cv.contains(term)?Json(cv.at(term)):Json();
        trace["midi"][term]=mv.contains(term)?Json(mv.at(term)):Json();
    }
    out["stepwise"]=std::move(trace);
    const int count=static_cast<int>(lineHits.size());
    out["fixed_timing"]=timingCeiling(cv,profile.value(),count,goal);
    {
        Json proof=boundProof(boundInputs(pair,terms,lead,dialect,weights,goal,0,plan,out["reader"]["executable_sha256"].asString()));
        if (o.contains("proof"))
            out["proof_check"]=proofCheck(o.at("proof"),proof,out["fixed_timing"]["status"].asString()=="conditional");
        out["fixed_timing"]["proof"]=std::move(proof);
    }
    // A lower member of a chord could overtake the original top note.
    // Require global attack locks and pitch locks on every competing key.
    if (locksField(plan["all_lanes"],"start")) {
        std::set<Tick> movable;
        const bool allPitch=locksField(plan["all_lanes"],"pitch");
        for (const auto& h:hits)
            if (h.lane==pin && !allPitch && !pinned.contains({h.n->start,h.n->pitch}))
                movable.insert(h.n->start);
        int forced=0;
        Json examples=Json::array();
        for (std::size_t i=1;i<lineHits.size();++i) {
            const auto& left=*lineHits[i-1]->n;
            const auto& right=*lineHits[i]->n;
            if (movable.contains(left.start) || movable.contains(right.start) ||
                std::abs(right.pitch-left.pitch)<=2) continue;
            ++forced;
            if (examples.size()<16) examples.push(JsonArray{left.start,right.start});
        }
        out["protected_timing"]=timingCeiling(cv,profile.value(),count,goal,forced);
        out["protected_timing"]["example_tick_pairs"]=std::move(examples);
    } else out["protected_timing"]=JsonObject{{"status","unavailable"},{"reason","Requires global start locks"}};
    // An instrument range or key whitelist is not a measured patch response.
    Json coverage=Json::object();
    for (const auto& [code,patch]:plan["patches"].asObject()) {
        const int lane=info.laneIndex(code);
        check(lane>=0 && patch.isObject(),"Unknown patch lane or invalid patch");
        std::map<std::pair<int,int>,Json> missing;
        int measuredCount=0,total=0;
        for (const auto& n:score.tracks.at(lane).notes) {
            Json probe=Json::object();
            patchStatus(probe,n,info.lanes.at(lane),dialect,plan);
            ++total;
            if (probe["probe_status"].asString()=="measured") { ++measuredCount; continue; }
            const int trigger=static_cast<int>(probe["trigger_key"].asInt(-1));
            const auto key=std::make_pair(n.pitch,trigger);
            auto& row=missing[key];
            if (row.isNull()) row=JsonObject{{"written",n.pitch},{"trigger",probe["trigger_key"]},
                {"first_tick",n.start},{"first_seconds",tm.tickToSeconds(n.start)},{"statuses",Json::object()}};
            const auto status=probe["probe_status"].asString();
            row["statuses"][status]=row["statuses"][status].asInt()+1;
        }
        Json issues=Json::array();
        for (auto& entry:missing) issues.push(std::move(entry.second));
        coverage[code]=JsonObject{{"attacks",total},{"measured_above_floor",measuredCount},
            {"other_keys",issues},{"audibility","unknown"}};
    }
    for (std::size_t i=0;i<score.tracks.size();++i) {
        const auto& code=info.lanes.at(i).code;
        const auto& t=score.tracks[i];
        if (coverage.contains(code) || t.notes.empty()) continue;
        std::map<int,int> keyCounts;
        for (const auto& n:t.notes) ++keyCounts[n.pitch];
        Json written=Json::array();
        for (const auto& [key,num]:keyCounts) written.push(JsonArray{key,num});
        coverage[code]=JsonObject{{"attacks",static_cast<std::int64_t>(t.notes.size())},{"measured_above_floor",0},
            {"unmeasured_written_keys",written},{"trigger_offset",Json()},{"audibility","unknown"}};
    }
    out["patch_coverage"]=std::move(coverage);
    out["ordered_lanes"]=names;
    std::stable_sort(hits.begin(),hits.end(),[](const Hit& x,const Hit& y){
        return std::tie(x.n->start,x.lane,x.n->pitch)<std::tie(y.n->start,y.lane,y.n->pitch);
    });
    // Report declarations separately from verified MIDI gate gaps. A TAKE
    // or ringing voice may carry through a nominal mute.
    Json form=Json::array(),gateWindows=Json::array();
    for (std::size_t s=0;s<built->doc.sections.size();++s) {
        const auto& sec=built->doc.sections[s];
        const auto first=score.sections.at(s).startBar;
        Json takes=Json::array(),mutes=Json::array();
        for (const auto& [lane,take]:sec.takes)
            takes.push(JsonObject{{"lane",lane},{"events",static_cast<std::int64_t>(take.notes.size())},{"preserve_edges",take.preserveEdges}});
        for (const auto& mute:sec.mutes) {
            Json who=Json::array();
            for (const auto& target:mute.who) who.push(target);
            mutes.push(JsonObject{{"from_bar",first+mute.a+1},{"through_bar",first+mute.b+1},
                {"start_step",mute.st},{"end_step",mute.en},{"targets",who}});
        }
        form.push(JsonObject{{"section",static_cast<std::int64_t>(s+1)},{"name",sec.name},{"first_bar",first+1},{"bars",sec.bars},
            {"start_tick",tm.barToTick(first)},{"end_tick",tm.barToTick(first+sec.bars)},
            {"takes",takes},{"mutes",mutes}});
    }
    Tick until=0;
    int gapCount=0;
    auto recordGap=[&](Tick next) {
        if (next<=until) return;
        ++gapCount;
        if (gateWindows.size()<2048) gateWindows.push(JsonArray{until,next});
    };
    for (const auto& h:hits) {
        recordGap(h.n->start);
        until=std::max(until,h.end());
    }
    recordGap(tm.barToTick(last.startBar+last.bars));
    out["form"]=std::move(form);
    out["gate_gaps"]=JsonObject{{"count",gapCount},{"windows",gateWindows},{"omitted",gapCount-static_cast<int>(gateWindows.size())},
        {"basis","Half-open absolute tick ranges with no active MIDI notes. Sustain and audio tails unmeasured."}};
    // Use actual note-off ticks across sections. A MIDI gate alone cannot
    // show the release of a sampler or the effect of a sustain pedal.
    struct Cue { std::string kind; Pair p; int rank; };
    std::map<std::tuple<std::string,int,int,int>,Cue> best;
    std::vector<Hit> live;
    auto record=[&](const std::string& kind,Hit a,Hit b,Tick overlap,int rank) {
        const auto key=std::make_tuple(kind,a.lane,b.lane,b.bar);
        if (!best.contains(key) || best.at(key).rank<rank) best.insert_or_assign(key,Cue{kind,{a,b,overlap},rank});
    };
    std::size_t comparisons=0;
    for (auto b:hits) {
        if (score.tracks[b.lane].channel==9) continue;
        std::erase_if(live,[&](const Hit& x){return x.end()+30<b.n->start;});
        for (auto a:live) {
            check(++comparisons<=4000000,"Pair scan limit exceeded");
            if (a.lane==b.lane) continue;
            const Tick overlap=std::min(a.end(),b.end())-b.n->start;
            const int interval=std::abs(a.n->pitch-b.n->pitch);
            if (overlap>0 && (a.lane==pin || b.lane==pin)) {
                const int diff=(a.lane==pin?1:-1)*(b.n->velocity-a.n->velocity);
                if (diff>=15) record("foreground",a,b,overlap,diff);
            }
            if (overlap>=60 && interval<=2) record("spacing",a,b,overlap,static_cast<int>(overlap));
            if (overlap<=0 && overlap>=-15 && interval<=5) record("handoff",a,b,overlap,static_cast<int>(overlap));
        }
        live.push_back(b);
    }
    std::vector<Cue> choices;
    for (const auto& entry:best) {
        const auto& p=entry.second.p;
        if ((!bar || p.b.bar+1==bar) && (focus<0 || p.a.lane==focus || p.b.lane==focus)) choices.push_back(entry.second);
    }
    std::stable_sort(choices.begin(),choices.end(),[](const Cue& a,const Cue& b){
        if (a.kind!=b.kind) return a.kind<b.kind;
        return a.rank>b.rank;
    });
    std::set<std::string> kinds;
    std::set<StableId> used;
    for (const auto& cue:choices) {
        if (questions.size()>=limit) break;
        const auto& [a,b,overlap]=cue.p;
        if (kinds.contains(cue.kind) || used.contains(a.n->id) || used.contains(b.n->id)) continue;
        kinds.insert(cue.kind);
        used.insert(a.n->id); used.insert(b.n->id);
        const auto& s=score.sections[b.section];
        const int offset=b.bar-s.startBar;
        const auto meter=tm.meterAtBar(b.bar);
        Json comparator=JsonObject{{"status","unmatched"},{"reason","No other section with this bar offset, meter, active lanes and comparable attacks."}};
        for (const auto& entry:best) {
            const auto& other=entry.second;
            const auto& x=other.p.a;
            const auto& y=other.p.b;
            if (other.kind!=cue.kind || x.lane!=a.lane || y.lane!=b.lane || y.section==b.section ||
                y.bar-score.sections[y.section].startBar!=offset || roles[y.bar]!=roles[b.bar] ||
                tm.meterAtBar(y.bar).numerator!=meter.numerator || tm.meterAtBar(y.bar).denominator!=meter.denominator ||
                std::abs(x.n->pitch-a.n->pitch)>12 || std::abs(y.n->pitch-b.n->pitch)>12 ||
                std::abs((y.n->start-tm.barToTick(y.bar))-(b.n->start-tm.barToTick(b.bar)))>120) continue;
            comparator=JsonObject{{"status","possible comparison"},{"bar",y.bar+1},{"seconds",tm.tickToSeconds(y.n->start)},
                {"reason","Matching lane pair, active lanes, meter, section offset, register and near beat. Phrase function unverified."}};
            break;
        }
        Json one=identify(a,score,info,scopes,dialect,plan),two=identify(b,score,info,scopes,dialect,plan);
        const bool fg=cue.kind=="foreground", gap=cue.kind=="handoff";
        Json q=JsonObject{{"kind",cue.kind},{"events",JsonArray{one,two}},{"bar",b.bar+1},{"section",b.section+1},
            {"seconds",tm.tickToSeconds(b.n->start)},{"overlap_ticks",std::max<Tick>(0,overlap)},
            {"gap_ticks",std::max<Tick>(0,-overlap)},{"comparator",comparator},
            {"question",fg?"Can the lead still be heard during this overlap?":gap?"Is the handoff distinct at this release?":"Is the close spacing intentional?"},
            {"counterevidence",fg?"Velocity is not patch loudness.":gap?"Sustain and release tails are unmeasured.":"Intentional doubling can be desirable."},
            {"confidence","Verified note events. Perceptual effect unknown."},{"protect","Keep the original, timing, controls, locks and routing."},
            {"test","Listen across the indicated onset and release in the existing mix."},
            {"stop","Keep the original if the relationship is intentional or the evidence is inconclusive."}};
        if (one["event_id"].isString() && two["event_id"].isString())
            q["observation_key"]=sha256Hex(Json(JsonArray{cue.kind,one["event_id"],two["event_id"]}).dump());
        if (fg) q["competing_velocity_minus_lead"]=cue.rank;
        const auto values=analysis::measureSection(score,s);
        if (auto it=values.find("texture.sustained_overlap");it!=values.end() && it->second.measured)
            q["section_sustained_overlap"]=it->second.value;
        questions.push(q);
    }
    out["scope"]=JsonObject{{"attacks",static_cast<std::int64_t>(hits.size())},{"active",static_cast<std::int64_t>(active.size())},
        {"silent",static_cast<std::int64_t>(score.sections.size()*score.tracks.size()-active.size())},{"sections",static_cast<std::int64_t>(score.sections.size())},
        {"pair_checks",static_cast<std::int64_t>(comparisons)},{"eligible_groups",static_cast<std::int64_t>(choices.size())},{"suppressed",static_cast<std::int64_t>(choices.size()-kinds.size())},
        {"listening_scope","Pitched lanes. Note gates only."}};
    out["questions"]=questions;
    out["abstain"]=questions.size()==0;
    out["scope_reads"]=JsonObject{{"extracted",static_cast<std::int64_t>(scopes.entries.size())},{"reused",scopes.hits}};
    out["elapsed_seconds"]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    return out;
}

// MG-3606: one read-only fixed-timing ceiling row per title. Each row uses the
// same pair verification, known terms, bounds and timingCeiling as Suggest.
struct BatchItem {
    std::string id,version,lead,source,sourceSha,midi,midiSha,credit;
    std::string forced;  // optional hook-locked non-step count, digits only
};
std::string batchPath(const std::filesystem::path& base,const std::string& value) {
    if (value.empty()) return value;
    auto p=pathFromUtf8(value);
    if (p.is_relative()) p=base/p;
    const auto u8=p.lexically_normal().u8string();
    return std::string(reinterpret_cast<const char*>(u8.data()),u8.size());
}
std::vector<BatchItem> readBatch(const std::string& path) {
    const auto bytes=midi::readFileBytes(path,8*1024*1024);
    check(bytes.ok(),"Unreadable or oversized batch file");
    const std::string text(bytes->begin(),bytes->end());
    const auto base=pathFromUtf8(path).parent_path();
    std::vector<BatchItem> items;
    const auto parsed=Json::parse(text);
    if (parsed && parsed->isObject()) {
        // JSON: {"titles":[{id, lead, version, source, midi, credit}]}; source and
        // midi are a path or {path, sha256}.
        const Json& list=parsed.value();
        check(list["titles"].isArray(),"Expected a titles array");
        for (const auto& t:list["titles"].asArray()) {
            check(t.isObject(),"Expected title objects");
            BatchItem item{t["id"].asString(),t["version"].asString(),t["lead"].asString(),"","","","",t["credit"].asString(),
                           t["forced_non_steps"].isNull()?std::string():t["forced_non_steps"].dump()};
            auto file=[&](const Json& v,std::string& where,std::string& sha) {
                where=batchPath(base,v.isObject()?v["path"].asString():v.asString());
                if (v.isObject()) sha=v["sha256"].asString();
            };
            file(t["source"],item.source,item.sourceSha);
            file(t["midi"],item.midi,item.midiSha);
            items.push_back(std::move(item));
        }
    } else {
        // CSV: id and lead, a source (or reference) path; optional midi, credit,
        // version, source_sha256 and midi_sha256.
        // The reader returns the required columns only, so require the whole header.
        auto table=analysis::listen::parseCsv(text,{"id","lead"});
        if (table) table=analysis::listen::parseCsv(text,table->header);
        if (!table) throw std::runtime_error(table.error().message);
        std::map<std::string,std::size_t> col;
        for (std::size_t i=0;i<table->header.size();++i) col.emplace(table->header[i],i);
        check(col.contains("source") || col.contains("reference"),"Batch CSV needs a source column");
        const auto sourceColumn=col.contains("source")?"source":"reference";
        for (const auto& r:table->rows) {
            auto cell=[&](const std::string& name) {return col.contains(name)?r.at(col.at(name)):std::string();};
            items.push_back({cell("id"),cell("version"),cell("lead"),batchPath(base,cell(sourceColumn)),cell("source_sha256"),
                             batchPath(base,cell("midi")),cell("midi_sha256"),cell("credit"),cell("forced_non_steps")});
        }
    }
    check(!items.empty() && items.size()<=4096,"Expected 1 to 4096 titles");
    std::stable_sort(items.begin(),items.end(),[](const BatchItem& a,const BatchItem& b){return a.id<b.id;});
    for (std::size_t i=0;i<items.size();++i)
        check(!items[i].id.empty() && (!i || items[i].id!=items[i-1].id),"Empty or duplicate title id");
    return items;
}

Json batchRow(const BatchItem& item,chart::Dialect d,const std::string& weights,
              const analysis::WeightProfile& profile,double goal,const std::string& reader) {
    Json row=JsonObject{{"id",item.id},{"version",item.version.empty()?Json():Json(item.version)},{"lead",item.lead},
        {"status","unknown"},{"reason",Json()},{"source_sha256",Json()},{"credited_midi_sha256",Json()},
        {"lead_onsets",Json()},{"score",Json()},{"coverage",Json()},{"known_terms",Json::array()},{"known_count",0},
        {"unknown_terms",Json::array()},{"terms",Json::object()},{"fixed_timing_sum",Json()},
        {"current_span",Json()},{"p5",Json()},{"p95",Json()},{"ceiling_at_current_span",Json()},
        {"ceiling_at_span_119",Json()},{"ceiling_at_span_126",Json()},{"minimum_span_for_strict",Json()},
        {"maximum_p5",Json()},{"proof",Json()}};
    try {
        check(chart::dialectInfo(d).laneIndex(item.lead)>=0,"Unknown lead lane");
        int forced=-1;
        if (!item.forced.empty()) {
            check(item.forced.size()<=6 && std::all_of(item.forced.begin(),item.forced.end(),
                  [](char c){return c>='0' && c<='9';}),"Invalid forced_non_steps");
            forced=std::stoi(item.forced);
        }
        const auto input=midi::readFileBytes(item.source,262144);
        check(input.ok(),"Unreadable or oversized source");
        const std::string source(input->begin(),input->end());
        check(item.sourceSha.empty() || sha256Hex(source)==item.sourceSha,"Stale source SHA-256");
        std::optional<std::vector<std::uint8_t>> ref;
        if (!item.midi.empty()) {
            auto bytes=midi::readFileBytes(item.midi,32*1024*1024);
            check(bytes.ok(),"Unreadable or oversized MIDI");
            ref=std::move(bytes.value());
            check(item.midiSha.empty() || sha256Hex(*ref)==item.midiSha,"Stale MIDI SHA-256");
        } else check(!item.credit.empty(),"Supply a MIDI path or a credit");
        const auto pair=verifyPair(source,ref?&*ref:nullptr,d,item.credit);
        row["source_sha256"]=pair.chartHash;
        row["credited_midi_sha256"]=pair.midiHash;
        const auto terms=chartTerms(source,d,weights,item.lead);
        row["lead_onsets"]=terms.onsets;
        for (const auto& [id,w]:profile.weights)
            if (w>0) row[terms.values.contains(id)?"known_terms":"unknown_terms"].push(id);
        row["known_count"]=static_cast<std::int64_t>(row["known_terms"].size());
        const auto& cc=terms.report["composite"];
        const auto b=bounds(terms.values,profile,cc["value"].asDouble(),cc["coverage"].asDouble(),goal);
        row["score"]=b["score"];
        row["coverage"]=b["coverage"];
        // Gap to the term's own maximum (fit 1), in weighted points of the score.
        for (const auto& [id,t]:b["terms"].asObject())
            row["terms"][id]=JsonObject{{"value",t["value"]},{"weight",t["weight"]},
                {"gap_points",100*(t["weight"].asDouble()-t["contribution"].asDouble())}};
        if (const auto v=analysis::velocityPercentiles(chart::toComposition(pair.built.song,pair.built.doc))) {
            row["p5"]=v->first;
            row["p95"]=v->second;
            row["current_span"]=v->second-v->first;
        }
        check(forced<terms.onsets,"forced_non_steps exceeds the lead moves");
        const auto timing=timingCeiling(terms.values,profile,terms.onsets,goal);
        if (timing["status"].asString()!="conditional") {
            row["reason"]=timing["reason"];
            return row;
        }
        check(row["current_span"].isInt() && row["current_span"].asInt()==timing["observed_span"].asInt(),
              "Velocity percentiles differ from the measured span");
        row["fixed_timing_sum"]=timing["fixed_timing_sum"];
        row["ceiling_at_current_span"]=timing["at_observed_span"];
        row["ceiling_at_span_119"]=timing["at_span_119"];
        row["ceiling_at_span_126"]=timing["at_max_span"];
        row["minimum_span_for_strict"]=timing["minimum_span_for_strict_gain"];
        row["maximum_p5"]=timing["maximum_p5"];
        if (forced>=0) {
            // Hook-locked ceiling: the same forced non-step model as --plan's protected_timing.
            const auto locked=timingCeiling(terms.values,profile,terms.onsets,goal,forced);
            row["forced"]=JsonObject{{"forced_non_steps",forced},{"minimum_joint_loss",locked["minimum_joint_loss"]},
                {"ceiling_at_current_span",locked["at_observed_span"]},{"ceiling_at_span_119",locked["at_span_119"]},
                {"ceiling_at_span_126",locked["at_max_span"]},
                {"minimum_span_for_strict",locked["minimum_span_for_strict_gain"]},{"maximum_p5",locked["maximum_p5"]}};
        }
        row["proof"]=boundProof(boundInputs(pair,terms,item.lead,chart::dialectName(d),weights,goal,
                                            0,Json::object(),reader));
        row["status"]="conditional";
    } catch (const std::exception& e) {
        row["reason"]=e.what();
    }
    return row;
}

int suggestBatch(const Options& o) {
    for (const auto& [key,value]:o)
        check(key=="batch" || key=="out" || key=="json" || key=="require-above" || key=="dialect" || key=="weights",
              "--"+key+" is not accepted with --batch");
    check(o.contains("out") && !get(o,"out").empty(),"Supply --out with --batch");
    const auto dialect=o.contains("dialect")?get(o,"dialect"):"funk";
    const auto weights=o.contains("weights")?get(o,"weights"):"funk";
    const auto d=chart::dialectFromName(dialect);
    const auto profile=analysis::weightProfileFor(weights);
    check(profile || profile.error().code.rfind("range.",0)!=0,"Range profiles unsupported ("+(profile?std::string():profile.error().message)+")");  // MG-3706
    check(d && profile,"Unknown --dialect or --weights");
    check(!profile || !analysis::bandedProfile(profile.value()),"Banded profiles unsupported");  // MG-3683: bounds assume raw or point-target terms
    const double goal=numeric(o,"require-above",.90,0,1);
    const auto items=readBatch(get(o,"batch"));
    const auto out=pathFromUtf8(get(o,"out"));
    std::vector<std::string> inputs{get(o,"batch")};
    for (const auto& item:items) for (const auto* p:{&item.source,&item.midi}) if (!p->empty()) inputs.push_back(*p);
    std::vector<NamedFile> read;
    for (const auto& p:inputs) read.push_back({"a file it reads",p});
    const auto clash=outputClash({{"--out",get(o,"out")}},read);  // MG-4755
    check(clash.empty(),clash);
    const auto reader=reviewReader(chart::ChartDocument{})["executable_sha256"].asString();
    Json rows=Json::array();
    int conditional=0,strict=0;
    for (const auto& item:items) {
        auto row=batchRow(item,*d,weights,profile.value(),goal,reader);
        if (row["status"].asString()=="conditional") {
            ++conditional;
            if (!row["minimum_span_for_strict"].isNull()) ++strict;
        }
        rows.push(std::move(row));
    }
    const int total=static_cast<int>(items.size());
    const Json counts=JsonObject{{"titles",total},{"conditional",conditional},{"unknown",total-conditional},
        {"strict_span_at_most_126",strict},{"no_strict_span_at_most_126",conditional-strict}};
    Json doc=JsonObject{{"schema","mg.suggest.batch/1"},{"require_above",goal},{"dialect",dialect},{"weights",weights},
        {"counts",counts},{"units","Scores and ceilings 0..1 as in suggest; gap_points in weighted points (x100)."},
        {"assumptions","Same attack ticks, meter, pitched population, pinned lead and known terms including leap recovery. Optimistic chart bound only. Velocity cannot establish audibility."},
        {"rows",rows}};
    {
        std::ofstream file(out,std::ios::binary|std::ios::trunc);
        file<<doc.dump()<<'\n';
        check(static_cast<bool>(file.flush()),"Cannot write --out");
    }
    if (o.contains("json")) std::cout<<Json(JsonObject{{"schema","mg.suggest.batch/1"},{"counts",counts}}).dump()<<'\n';
    else std::cout<<"Wrote "<<total<<" rows: "<<conditional<<" conditional, "<<total-conditional<<" unknown, "
                  <<strict<<" with a strict span at most 126\n";
    return 0;
}

// MG-3641: `suggest --score-batch BATCH.json --out REPORT.json`: O and N candidate pairs in one start. Each row holds
// the single `suggest --json` object of the pair (same options, without the wall-clock elapsed_seconds), the chart
// analysis with O as original and the lead as lead_lane (v1 metrics and chart_v2), and for candidates the E1 delta.
// Contract: specs/3641-mg-3641-chart-batch-scorer/contracts/score-batch.md.
struct ScorePair {
    std::string id,source,sourceSha,midi,midiSha;
};
struct ScoreBatch {
    std::string dialect,weights,lead;
    ScorePair original;
    std::vector<ScorePair> candidates;
};
bool holdoutPath(const std::string& p) {
    std::string lower(p);
    std::transform(lower.begin(),lower.end(),lower.begin(),[](unsigned char c){return static_cast<char>(std::tolower(c));});
    return lower.find("holdout")!=std::string::npos;
}
ScorePair scorePair(const std::filesystem::path& base,const Json& j,const std::string& id) {
    check(j.isObject(),"Expected {source, midi} for "+id);
    ScorePair p{id,"","","",""};
    auto file=[&](const char* key,std::string& where,std::string& sha) {
        const Json& v=j[key];
        check(v.isString() || (v.isObject() && v["path"].isString()),std::string("Missing ")+key+" for "+id);
        where=batchPath(base,v.isObject()?v["path"].asString():v.asString());
        check(!where.empty(),std::string("Empty ")+key+" path for "+id);
        check(!holdoutPath(where),"Refused: a holdout path");
        if (v.isObject() && v.contains("sha256")) {
            check(v["sha256"].isString(),std::string("Invalid ")+key+" sha256 for "+id);
            sha=v["sha256"].asString();
        }
    };
    file("source",p.source,p.sourceSha);
    if (id!="original" && j["midi"].isNull()) {  // compiled here with O's credit and written to --midi-dir
        check(!id.empty() && id.size()<=64 && std::all_of(id.begin(),id.end(),[](char c){
            return std::isalnum(static_cast<unsigned char>(c)) || c=='-' || c=='_' || c=='.';}) && id.front()!='.',
            "A candidate without midi needs an id of letters, digits, '-', '_' or '.': "+id);
        return p;
    }
    file("midi",p.midi,p.midiSha);
    return p;
}
ScoreBatch readScoreBatch(const std::string& path) {
    check(!holdoutPath(path),"Refused: a holdout path");
    const auto bytes=midi::readFileBytes(path,8*1024*1024);
    check(bytes.ok(),"Unreadable or oversized batch file");
    const auto parsed=Json::parse(std::string(bytes->begin(),bytes->end()));
    check(parsed && parsed->isObject() && parsed.value()["schema"].asString()=="mg.suggest.score_batch.input/1",
          "Expected an mg.suggest.score_batch.input/1 object");
    const Json& doc=parsed.value();
    ScoreBatch b{doc["dialect"].asString(),doc["weights"].asString(),doc["lead"].asString(),{},{}};
    const auto d=chart::dialectFromName(b.dialect);
    {
        const auto wp=analysis::weightProfileFor(b.weights);
        check(wp || wp.error().code.rfind("range.",0)!=0,"Range profiles unsupported ("+(wp?std::string():wp.error().message)+")");  // MG-3706
    }
    check(d && analysis::weightProfileFor(b.weights),"Unknown dialect or weights");
    check(!analysis::bandedProfile(analysis::weightProfileFor(b.weights).value()),"Banded profiles unsupported");  // MG-3683
    check(chart::dialectInfo(*d).laneIndex(b.lead)>=0,"Unknown lead lane");
    const auto base=pathFromUtf8(path).parent_path();
    b.original=scorePair(base,doc["original"],"original");
    check(doc["candidates"].isArray() && doc["candidates"].size()>=1 && doc["candidates"].size()<=4096,
          "Expected 1 to 4096 candidates");
    std::set<std::string> ids;
    for (const auto& c:doc["candidates"].asArray()) {
        check(c.isObject() && c["id"].isString() && !c["id"].asString().empty(),"Every candidate needs an id");
        const auto id=c["id"].asString();
        check(ids.insert(id).second,"Duplicate candidate id "+id);
        b.candidates.push_back(scorePair(base,c,id));
    }
    return b;
}
Json scoreBatchRow(ScorePair p,const ScoreBatch& b,chart::Dialect d,const std::string& originalText,bool strict,
                   const std::string& credit="",const std::string& midiDir="") {
    Json row=JsonObject{{"id",p.id},{"status","error"},{"reason",Json()},{"suggest",Json()},{"analysis",Json()}};
    try {
        if (p.midi.empty()) {  // the chart compiled with O's credit, as midi-export writes it
            check(!midiDir.empty(),"Supply --midi-dir for candidates without midi");
            const auto input=midi::readFileBytes(p.source,262144);
            check(input.ok(),"Unreadable or oversized source");
            const std::string text(input->begin(),input->end());
            check(p.sourceSha.empty() || sha256Hex(text)==p.sourceSha,"Stale source SHA-256");
            const auto built=verifyPair(text,nullptr,d,credit);
            const auto path=pathFromUtf8(midiDir)/pathFromUtf8(p.id+".mid");
            std::ofstream file(path,std::ios::binary|std::ios::trunc);
            file.write(reinterpret_cast<const char*>(built.midi.data()),static_cast<std::streamsize>(built.midi.size()));
            check(static_cast<bool>(file.flush()),"Cannot write the candidate MIDI");
            const auto u8=path.u8string();
            p.midi.assign(reinterpret_cast<const char*>(u8.data()),u8.size());
            row["midi_path"]=p.midi;
        }
        Options o{{"reference-midi",p.midi},{"dialect",b.dialect},{"weights",b.weights},{"lead",b.lead}};
        if (!p.sourceSha.empty()) o["source-sha256"]=p.sourceSha;
        if (!p.midiSha.empty()) o["midi-sha256"]=p.midiSha;
        const auto full=suggest(p.source,o);
        Json kept=Json::object();
        for (const auto& [k,v]:full.asObject()) if (k!="elapsed_seconds") kept[k]=v;
        const auto input=midi::readFileBytes(p.source,262144);
        check(input.ok(),"Unreadable or oversized source");
        const auto report=chart::analyzeChart(std::string(input->begin(),input->end()),d,
            JsonObject{{"weights",b.weights},{"lead_lane",b.lead},{"original",originalText}});
        if (!report) throw std::runtime_error(report.error().code+": "+report.error().message);
        row["suggest"]=std::move(kept);
        row["analysis"]=report.value();
        row["status"]="scored";
    } catch (const std::exception& e) {
        if (strict) throw;
        row["reason"]=e.what();
    }
    return row;
}
int suggestScoreBatch(const std::string& positional,const Options& o) {
    const auto start=std::chrono::steady_clock::now();
    check(positional.empty(),"Give either FILE.mgchart or --score-batch, not both");
    for (const auto& [key,value]:o)
        check(key=="score-batch" || key=="out" || key=="json" || key=="midi-dir",
              "--"+key+" is not accepted with --score-batch");
    check(o.contains("out") && !get(o,"out").empty(),"Supply --out with --score-batch");
    check(!holdoutPath(get(o,"out")),"Refused: a holdout path");
    const auto b=readScoreBatch(get(o,"score-batch"));
    const auto d=chart::dialectFromName(b.dialect);
    const auto out=pathFromUtf8(get(o,"out"));
    // MG-4755: --out and the MIDI files made in --midi-dir against each other and against every file read.
    std::vector<NamedFile> read{{"a file it reads",get(o,"score-batch")},{"a file it reads",b.original.source},{"a file it reads",b.original.midi}};
    std::vector<NamedFile> made{{"--out",get(o,"out")}};
    for (const auto& c:b.candidates) {
        read.push_back({"a file it reads",c.source});
        read.push_back({"a file it reads",c.midi});
        if (c.midi.empty() && o.contains("midi-dir"))
            made.push_back({"the MIDI file of candidate "+c.id,pathToUtf8(pathFromUtf8(get(o,"midi-dir"))/pathFromUtf8(c.id+".mid"))});
    }
    const auto clash=outputClash(made,read);
    check(clash.empty(),clash);
    const auto originalBytes=midi::readFileBytes(b.original.source,262144);
    check(originalBytes.ok(),"Unreadable or oversized original source");
    const std::string originalText(originalBytes->begin(),originalBytes->end());
    const auto original=scoreBatchRow(b.original,b,*d,originalText,true);  // an O that cannot be scored stops the run
    const std::string credit=original["suggest"]["credit"].asString();
    const std::string midiDir=o.contains("midi-dir")?get(o,"midi-dir"):std::string();
    if (!midiDir.empty()) {
        check(!holdoutPath(midiDir),"Refused: a holdout path");
        std::error_code e;
        check(std::filesystem::is_directory(pathFromUtf8(midiDir),e),"--midi-dir must be an existing folder");
    }
    const char* term="melody.interval_entropy";
    const Json& oKnown=original["suggest"]["chart"]["known"];
    Json rows=Json::array();
    int scored=0;
    for (const auto& c:b.candidates) {
        auto row=scoreBatchRow(c,b,*d,originalText,false,credit,midiDir);
        if (row["status"].asString()=="scored") {
            ++scored;
            const Json& cKnown=row["suggest"]["chart"]["known"];
            const bool known=cKnown[term].isNumber() && oKnown[term].isNumber();
            row["e1"]=JsonObject{{"term",term},{"candidate",cKnown[term].isNumber()?cKnown[term]:Json("unknown")},
                {"original",oKnown[term].isNumber()?oKnown[term]:Json("unknown")},
                {"delta",known?Json(cKnown[term].asDouble()-oKnown[term].asDouble()):Json("unknown")}};
        } else row["e1"]=Json();
        rows.push(std::move(row));
    }
    const int total=static_cast<int>(b.candidates.size());
    const Json counts=JsonObject{{"candidates",total},{"scored",scored},{"error",total-scored}};
    Json doc=JsonObject{{"schema","mg.suggest.score_batch/1"},{"dialect",b.dialect},{"weights",b.weights},{"lead",b.lead},
        {"reader",reviewReader(chart::ChartDocument{})},{"original",original},{"candidates",rows},{"counts",counts},
        {"e1_note","E1 is reported only here; MG-3640 owns any rule on it."},
        {"elapsed_seconds",std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()}};
    {
        std::ofstream file(out,std::ios::binary|std::ios::trunc);
        file<<doc.dump()<<'\n';
        check(static_cast<bool>(file.flush()),"Cannot write --out");
    }
    if (o.contains("json")) std::cout<<Json(JsonObject{{"schema","mg.suggest.score_batch/1"},{"counts",counts}}).dump()<<'\n';
    else std::cout<<"Scored "<<scored<<" of "<<total<<" candidates against the original\n";
    return 0;
}
} // namespace

int runSuggest(const std::string& path,const std::map<std::string,std::string>& opts) {
    try {
        if (opts.contains("score-batch")) return suggestScoreBatch(path,opts);  // MG-3641
        if (opts.contains("batch")) {
            check(path.empty(),"Give either FILE.mgchart or --batch, not both");
            return suggestBatch(opts);
        }
        const auto report=suggest(path,opts);
        if (opts.contains("json")) std::cout<<report.dump()<<'\n';
        else {
            std::cout<<"Verified "<<report["track"].asString()<<"  CHART "<<report["chart"]["score"].asDouble()
                     <<"  MIDI "<<report["midi"]["score"].asDouble()<<'\n';
            if (report["abstain"].asBool()) std::cout<<"No supported next check.\n";
            for (const auto& q:report["questions"].asArray()) {
                if (q.contains("bar")) std::cout<<"Bar "<<q["bar"].asInt()<<" ("<<q["seconds"].asDouble()<<" s) ";
                else std::cout<<q["metric"].asString()<<" ";
                std::cout<<q["question"].asString()<<' '<<q["counterevidence"].asString()<<'\n';
            }
        }
        return 0;
    } catch (const std::exception& e) {
        std::cerr<<"suggest: "<<e.what()<<'\n';
        return 5;
    }
}
