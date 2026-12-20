# Contract: MG-2029 form inference

```cpp
namespace mg::analysis {
struct FormUnit { int startBar; int bars; std::string letter; int repeats; int transpose; double similarity; int onsets; };
struct FormReading { std::vector<FormUnit> units; std::string form; std::string basis; };
FormReading inferForm(const Composition& c);
Json formReadingJson(const FormReading& r);
}
```

- Read-only, deterministic, Qt-free; drums and percussion (role or channel 10) are ignored.
- Test: `evaluation.form_inference` (program `form_inference_check`, PASS on "form_inference_check: OK").
