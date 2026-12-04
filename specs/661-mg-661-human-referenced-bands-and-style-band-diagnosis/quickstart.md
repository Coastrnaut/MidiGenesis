# Quickstart: validate MG-661

```bash
cmake --preset windows-msvc
cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'
ctest --preset windows-msvc-release -N -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges|governance\.r6_style_band_sources)"   # Total Tests: 3
R6RX='^^(core\.r6_style_bands^|core\.r6_genre_soft_ranges^|governance\.r6_style_band_sources)' cmd //c 'start /belownormal /wait /b ctest --preset windows-msvc-release -R %R6RX% -j 8 & call exit %^errorlevel%'
```

Expected: 3/3 pass. `core.r6_style_bands` prints `r6_style_bands_check: OK` (frozen file equals the built-in table,
6 planted defects refused with their codes, planted valid band found and diagnosed); `core.r6_genre_soft_ranges`
prints `r6_genre_soft_ranges_check: OK`; the governance test prints `style band sources: OK`.
