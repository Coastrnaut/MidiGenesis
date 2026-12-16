#pragma once

#include "midigenesis/generators/performance_edit.h"
#include "midigenesis/generators/algorithmic_form.h"
#include "midigenesis/generators/generators.h"
#include "midigenesis/generators/integer_sequences.h"
#include "midigenesis/generators/narrative_energy.h"
#include "midigenesis/generators/phrase_architecture.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <set>

namespace mg::gen::windows {

inline const PerformanceEditor* editor(const std::string& id) {
    static const auto table=[] {
        std::map<std::string,PerformanceEditor> t;
        for (auto kind:phrase::allStructures()) {
            // Compound period differs from two sentences only in cadence
            // pitch, which this performance projection never chooses.
            if (kind==phrase::Structure::CompoundPeriod) continue;
            t["phrase_"+phrase::structureId(kind)]={"start duration velocity","grid","existing unit boundaries and cadence windows, no new material"};
        }
        for (auto name:{"af_rondo","af_sonata"})
            t[name]={"start duration velocity","grid","existing half-beat attacks, form-specific head and interior levels, minimum five bars"};
        t["pc_ostinato_development"]={"start duration velocity","grid","stage-specific GM keys on existing pulses"};
        t["pc_call_response"]={"start duration velocity","grid","only existing paired kick/snare and tom responses in the same lane"};
        t["euclid_drum_layers"]={"start duration velocity","grid","existing GM kick, snare and closed hat pulse matches"};
        t["clave_son"]={"start duration velocity","grid","existing GM 75 timeline hits only"};
        t["rg_hocket"]={"start duration velocity","grid","observed register handoffs near half beats only"};
        t["is_vdc_fill"]={"start duration velocity","grid","existing attacks near staged radical inverse positions"};
        t["is_stern_brocot_polyrhythm"]={"start duration velocity","grid","existing lower and upper register pulse matches"};
        t["fractal_subdivision_rhythm"]={"start duration velocity","grid","match existing onsets at subdivision boundaries"};
        t["ne_density_staging"]={"start duration","grid","existing onsets at density-stage cell boundaries"};
        return t;
    }();
    const auto it=table.find(id);
    return it==table.end()?nullptr:&it->second;
}

struct Window {
    Tick tick, cap;
    int level;
};

inline Result<std::vector<Note>> apply(const std::string& id, const std::vector<Note>& source,
                                        const StrategyInput& in, RandomStream& rng) {
    using Output=Result<std::vector<Note>>;
    auto out=source;
    const auto& tm=in.ctx.timeMap;
    const auto at=[&](int bar){return in.ctx.barTick(in.startBar+bar);};
    const auto beatAt=[&](int bar){return tm.ticksPerBeat(in.startBar+bar);};
    const auto origin=at(0);
    const int mid=in.low+(in.high-in.low)/2;
    std::map<Tick,std::vector<std::size_t>> attacks;
    for (std::size_t i=0;i<source.size();++i) attacks[source[i].start].push_back(i);

    // Compute landmarks only. No call to realization, chord selection or
    // note emission. Repeated landmarks never create additional attacks.
    std::map<Tick,Window> marks;
    auto mark=[&](Tick t,Tick duration,int velocity){marks[t]={t,duration,velocity};};
    const auto form=id.starts_with("af_") ? af::formPlan(id,in.bars) : std::string{};
    if (id.starts_with("af_") && in.bars<af::kMinBars) return out;
    if (id.starts_with("phrase_")) {
        for (auto kind:phrase::allStructures()) {
            if (id!="phrase_"+phrase::structureId(kind)) continue;
            const auto plan=phrase::makePlan(kind,static_cast<int>(in.param("unit_bars")));
            if (!plan) return plan.error();
            for (int base=0;base<in.bars;base+=plan->totalBars) {
                for (const auto& unit:plan->units) {
                    const int b=base+unit.startBar;
                    if (b>=in.bars) break;
                    const int end=b+unit.bars;
                    const Tick limit=at(std::min(end,in.bars));
                    const bool head=std::any_of(plan->phrases.begin(),plan->phrases.end(),
                        [&](const auto& p){return p.startBar==unit.startBar;});
                    mark(at(b),limit-at(b),head?96:84);
                    if (unit.function==phrase::Function::Continuation && end<=in.bars) {
                        const auto split=at(b)+(limit-at(b))/2;
                        mark(split,limit-split,84);
                    }
                }
                for (const auto& cadence:plan->cadences) {
                    const int b=base+cadence.bar;
                    if (b<in.bars) mark(at(b),cadence.elided?beatAt(b):at(b+1)-at(b),100);
                }
            }
        }
    }
    if (id=="ne_density_staging") {
        if (in.bars<ne::kMinBars) return out;
        const auto curve=ne::targetCurve(id,in.bars,rng);
        if (!curve) return curve.error();
        for (int b=0;b<in.bars;++b) {
            const Tick h=beatAt(b)/2;
            if (h<1) return Output::fail("edit.grid","Invalid half beat");
            const int n=static_cast<int>((at(b+1)-at(b))/h);
            if (!n) return Output::fail("edit.grid","Empty bar");
            const int count=ne::onsetsFor(curve->at(b).density,n);
            for (int i=0;i<count;++i)
                mark(at(b)+h*(i*n/count),h*(((i+1)*n/count)-(i*n/count)),0);
        }
    }
    if (id=="is_vdc_fill") {
        const int base=2+static_cast<int>(rng.below(2));
        const int growth=1+static_cast<int>(rng.below(2));
        for (int b=0;b<in.bars;++b) {
            const Tick h=beatAt(b)/2;
            if (h<1) return Output::fail("edit.grid","Invalid half beat");
            const int n=static_cast<int>((at(b+1)-at(b))/h);
            std::set<int> slots;
            for (int k=0;k<4096 && static_cast<int>(slots.size())<std::min(n,2+b*growth);++k) {
                auto [p,q]=intseq::vanDerCorput(k,base);
                const auto s=static_cast<int>(p*n/q);
                if (slots.insert(s).second) mark(at(b)+s*h,h,s?78:92);
            }
        }
    }
    if (id=="fractal_subdivision_rhythm") {
        FractalSpec spec;
        spec.depth=static_cast<int>(in.param("depth"));
        spec.keepProbability=0.7;
        for (int b=0;b<in.bars;++b) {
            auto segments=fractalSubdivide(at(b),at(b+1)-at(b),spec,rng);
            if (!segments) return segments.error();
            for (const auto& s:segments.value()) mark(s.start,s.duration,70+8*s.level);
        }
    }
    std::vector<std::pair<Tick,Tick>> pairs;
    std::size_t offset=0;
    if (id=="is_stern_brocot_polyrhythm") {
        for (int i=1;i<64;++i) {
            const auto p=intseq::sternDiatomic(i),q=intseq::sternDiatomic(i+1);
            if (p<=6 && q<=6) pairs.emplace_back(p,q);
        }
        offset=static_cast<std::size_t>(rng.below(pairs.size()));
    }
    std::map<int,std::vector<bool>> masks;
    if (id=="euclid_drum_layers") {
        masks[gm::Kick]=euclidean(static_cast<int>(in.param("kick")),16);
        masks[gm::Snare]=euclidean(2,16,4);
        masks[gm::ClosedHat]=euclidean(static_cast<int>(in.param("hat")),16,1);
    }
    if (id=="clave_son") {
        masks[75].resize(32);
        for (auto i:{0,6,12,20,24}) masks[75][i]=true;
    }
    std::map<std::pair<int,Tick>,std::set<int>> kit;
    if (id=="pc_call_response") {
        for (const auto& n:source) {
            const int b=tm.tickToBar(n.start).bar-in.startBar;
            const Tick beat=beatAt(b), step=beat/(tm.meterAtBar(in.startBar+b).numerator==6?2:4);
            if (!step) return Output::fail("edit.grid","Invalid kit subdivision");
            const Tick slot=(n.start-at(b)+step/2)/step*step;
            if (std::abs(n.start-at(b)-slot)<=std::min<Tick>(15,beat/16)) kit[{b,slot}].insert(n.pitch);
        }
    }
    for (int b=0;b<in.bars;++b) {
        const Tick left=at(b),right=at(b+1),beat=beatAt(b),span=right-left,h=beat/2;
        if (beat<4) return Output::fail("edit.grid","Invalid beat length");
        const Tick tol=std::min<Tick>(15,beat/16);
        const auto first=attacks.lower_bound(left),last=attacks.lower_bound(right);
        for (auto it=first;it!=last;++it) {
            const auto& [on,group]=*it;
            const Tick pos=on-left;
            for (auto i:group) {
                const auto& n=source[i];
                const int key=n.pitch;
                Window w{on,0,0};
                if (!marks.empty()) {
                    auto m=marks.lower_bound(on-tol);
                    if (m==marks.end()) continue;
                    w=m->second;
                } else if (!form.empty()) {
                    const char label=form[static_cast<std::size_t>(b)];
                    const bool head=it==first;
                    const int strong=head?92:78,weak=head?84:70;
                    w={left+(pos+h/2)/h*h,0, label=='A'||label=='P' ? strong :
                        (label=='S'||label=='t' ? (head?86:74) : (label=='D' ? (head?80:70) : weak))};
                } else if (!pairs.empty()) {
                    const auto [p,q]=pairs[(offset+static_cast<std::size_t>(b))%pairs.size()];
                    const Tick count=key<mid?p:q;
                    const Tick slot=(pos*count+span/2)/span;
                    w={left+span*slot/count,span/(2*count),key<mid?(slot==0?94:82):74};
                } else if (!masks.empty()) {
                    if (!masks.contains(key)) continue;
                    const auto& mask=masks.at(key);
                    const Tick step=beatAt(0)/4, k=(on-origin+step/2)/step;
                    if (!mask[static_cast<std::size_t>(k)%mask.size()]) continue;
                    w={origin+k*step,60,key==gm::Kick?110:key==gm::ClosedHat?(k%2?65:80):100};
                } else if (id=="rg_hocket") {
                    if (it==attacks.begin() || group.size()!=1) continue;
                    const auto& prev=std::prev(it)->second;
                    if (prev.size()!=1 || (source[prev.front()].pitch<mid)==(key<mid)) continue;
                    const Tick slot=(pos+h/2)/h;
                    w={left+slot*h,h,slot==0?112:92};
                } else if (id.starts_with("pc_")) {
                    const Tick step=beat/(tm.meterAtBar(in.startBar+b).numerator==6?2:4);
                    const Tick slot=(pos+step/2)/step*step;
                    int v=0;
                    if (id=="pc_call_response") {
                        const auto& partner=kit[{b%2==0?b+1:b-1,slot}];
                        if (b%2==0) {
                            if (key==gm::Kick && partner.contains(41)) v=105;
                            if (key==gm::Snare && (partner.contains(50)||partner.contains(47))) v=100;
                        } else if ((key==41 && partner.contains(gm::Kick)) ||
                                   ((key==50||key==47) && partner.contains(gm::Snare))) v=100;
                    } else {
                        const int stage=4*b/in.bars;
                        if (key==76||key==77||key==56) v=slot==0?100:88;
                        if (stage>=1 && key==gm::Kick && (slot==0||slot==span/2)) v=slot==0?105:100;
                        if (stage>=2 && key==gm::Snare && (slot==span/4||slot==3*span/4)) v=100;
                        if (stage>=3 && key==gm::ClosedHat && slot%(2*step)==0) v=70;
                    }
                    if (!v) continue;
                    w={left+slot,0,v};
                } else continue;
                if (w.tick<left || w.tick>=right || std::abs(w.tick-on)>tol || w.tick>=n.end()) continue;
                if (w.tick<on && it!=attacks.begin() && std::prev(it)->first+tol>=w.tick) continue;
                if (w.tick>on && std::next(it)!=attacks.end() && std::next(it)->first-tol<=w.tick) continue;
                if (w.tick<on && std::any_of(source.begin(),source.end(),[&](const Note& other){
                    return other.pitch==key && other.start<on && other.end()>w.tick;
                })) continue;
                out[i].start=w.tick;
                out[i].duration=n.end()-w.tick;
                if (w.cap>0) out[i].duration=std::min(out[i].duration,w.cap);
                if (w.level) out[i].velocity=w.level;
            }
        }
    }
    return out;
}
} // namespace mg::gen::windows
