# Contract: exact time and musical position (MG-513)

```cpp
namespace mg {
struct MusicalPosition { int bar = 0; int beat = 0; Tick tick = 0; bool operator==(const MusicalPosition&) const = default; };
std::string formatPosition(const MusicalPosition&);                 // "3.1.0"
Result<MusicalPosition> parsePosition(std::string_view);             // time.bad_position
class TimeMap {  // additions only
  Rational tickToMicros(Tick) const;                 // exact; throws std::invalid_argument (negative), std::overflow_error (time.overflow)
  Tick microsToTick(std::int64_t micros) const;      // floor; micros <= 0 -> 0
  Tick microsToTickExact(const Rational& micros) const;  // floor of an exact rational time
  MusicalPosition positionAt(Tick) const;            // throws on negative tick
  Result<Tick> tickAt(const MusicalPosition&) const; // time.bad_position
  MusicalPosition positionAtSeconds(double) const;   // floor to the microsecond, then to the tick
};
}
namespace mg::qt { class TransportService { MusicalPosition musicalPosition(); /* + describe() appends it */ }; }
```

These are core functions, not UI. Error codes are stable strings.
