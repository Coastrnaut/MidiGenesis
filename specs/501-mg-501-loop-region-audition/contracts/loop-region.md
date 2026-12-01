# Contract: loop region audition (MG-501)

```cpp
namespace mg::transport {
inline constexpr int kMaxLeadBars = 8;
struct LoopRegion { int fromBar, toBar, contextFromBar, contextToBar; Tick contextStart, regionStart, regionEnd, contextEnd;
                    double contextStartSeconds, regionStartSeconds, regionEndSeconds, contextEndSeconds; std::string text() const; };
Result<LoopRegion> planLoopRegion(const Composition& song, int fromBar, int toBar, int leadInBars = 1, int leadOutBars = 1);
}
```

Controller (MG-500 class): `Status setLoopRegion(int fromBar, int toBar, int leadIn = 1, int leadOut = 1)` (errors
`ab.not_loaded`, `ab.stale`, `ab.loop_external`, `transport.loop_bars`, `transport.loop_context`), `void clearLoop()`,
`const std::optional<transport::LoopRegion>& loopRegion() const`.

Panel object names added: `abAuditionLoopFrom`, `abAuditionLoopTo`, `abAuditionLeadIn`, `abAuditionLeadOut`,
`abAuditionLoopApply`, `abAuditionLoopClear`.
