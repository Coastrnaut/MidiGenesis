# Quickstart: MusicXML voices

1. Build Release through the build token (slot root):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Run `ctest --preset agent-ninja-release -R "core\.musicxml_voices|core\.r6_export_drop_report|cli\.r6_export_report|export\.musicxml_xsd"`.
3. Expect `musicxml_voices_check: OK`: the planted half-plus-quarter chord reads back as C4 half in voice 1 and E4
   quarter in voice 2, no `chord_duration` item; a one-length song has no `<backup>`.
