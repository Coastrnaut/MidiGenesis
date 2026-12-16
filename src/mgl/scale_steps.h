#pragma once
// Counting in scale steps, shared by theme following (MG-620), DEVELOPMENT (MG-637) and the DIATONIC move of a theme (MG-1409).
// Moved unchanged out of directives.cpp and theme_follow.cpp. Private to src/mgl.
#include <cstddef>
#include <vector>

namespace mg::mgl {

// The scale degree of a MIDI pitch, octaves included; a pitch outside the scale takes the degree below it.
inline int absoluteDegree(int pitch, int tonic, const std::vector<int>& iv) {
    const int n = static_cast<int>(iv.size());
    const int rel = pitch - tonic;
    const int oct = rel >= 0 ? rel / 12 : -((-rel + 11) / 12);
    const int r = rel - oct * 12;
    int i = 0;
    for (int k = 0; k < n; ++k)
        if (iv[static_cast<std::size_t>(k)] <= r) i = k;
    return oct * n + i;
}

inline int degreePitch(int degree, int tonic, const std::vector<int>& iv) {
    const int n = static_cast<int>(iv.size());
    const int oct = degree >= 0 ? degree / n : -((-degree + n - 1) / n);
    const int i = degree - oct * n;
    return tonic + oct * 12 + iv[static_cast<std::size_t>(i)];
}

// The pitch `steps` scale steps away; a pitch outside the scale keeps its distance from the degree below it.
inline int moveBySteps(int pitch, int steps, int tonic, const std::vector<int>& iv) {
    const int degree = absoluteDegree(pitch, tonic, iv);
    return degreePitch(degree + steps, tonic, iv) + pitch - degreePitch(degree, tonic, iv);
}

}  // namespace mg::mgl
