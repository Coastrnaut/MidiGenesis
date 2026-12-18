# MG-3654 amendment 002 (owner decision 214): the 400's harness system texts and PROMPT templates, kept as data beside
# the decision-206 guides. Each file's LF bytes match the hand-entered pin below (independent of resources/MANIFEST.json),
# the manifest row carries the same sha256, no file holds a CR, the templates hold their <<BRIEF>> <<FORMAT>> <<EXAMPLE>>
# slots, and the pool form is the source form with the one frame line swapped (the harness make_prompts rule).
# Amendment 004: the two example charts as sent are pinned the same way; being send forms, they end without an LF.
cmake_minimum_required(VERSION 3.25)
set(G "${REPO}/resources/factory/guides")
set(pins
    "harness-funk-system.txt|557edda8e2add466cc07958443239ecd1b950b55685226d88010e30b2899cd1e"
    "harness-industrial-system.txt|1ee6769d526fb30d25aee5358b90e3a2b501c130da7c406f9467b336270f845b"
    "harness-funk-prompt.md|fadea27c7fdec866dddd5a214372db41803b7b28bd43fe10f7960654e3de625f"
    "harness-industrial-prompt.md|4fe1581d3f0f8580cbe3d8ddf6a06ceb3ed94ed43fd46ddb667a858801596c23"
    "harness-industrial-prompt-pool.md|c1c4fd74e0650a2c6f23ed582f038ad47d61327c2591c534cd81fa38dd27e9f3"
    # Amendment 004: the example charts as sent (stripped, no final LF): funk example.txt, industrial before-r4.
    "harness-funk-example.txt|af453660e4bc3a692526d6be3bc49c4a0fa1a89626ec6a58088726b09ef28fe2"
    "harness-industrial-example.txt|1957246d1e1c0602c1e5abdd59d150aa03d8dae443296be8a52cef4fafd3c284"
    # Amendment 005: the three industrial twist blocks as twists.py inserted them (X1 only).
    "harness-industrial-twist-1.txt|2576f9ca65acf6c90c57e5c1d22d2d4cb14148debd5d04c4dcd841f2d11afb85"
    "harness-industrial-twist-2.txt|703f69fdbc3fafe7156be3381918ba468cdc02804a4458d7837196822b721ce1"
    "harness-industrial-twist-3.txt|e7badc554c649c8674379e10d678920226f41be6f5e4f91a74e8818786af5eb9")
file(READ "${REPO}/resources/MANIFEST.json" manifest)
foreach(p IN LISTS pins)
    string(REPLACE "|" ";" p "${p}")
    list(GET p 0 name)
    list(GET p 1 want)
    file(READ "${G}/${name}" lf)  # file(READ) drops CR bytes on Windows: the CR check reads the bytes as hex
    file(READ "${G}/${name}" hex HEX)
    string(REGEX MATCH "^(..)*0d" crm "${hex}")
    if(crm)
        set(cr 0)
    else()
        set(cr -1)
    endif()
    string(SHA256 got "${lf}")
    if(NOT got STREQUAL want)
        message(FATAL_ERROR "${name}: sha256 ${got}, pinned ${want}")
    endif()
    if(NOT cr EQUAL -1 AND NOT ALLOW_CRLF_CHECKOUT)
        message(FATAL_ERROR "${name}: holds a CR (eol=lf in .gitattributes)")
    endif()
    string(FIND "${manifest}" "\"path\": \"resources/factory/guides/${name}\", \"schema_version\": 1, \"sha256\": \"${want}\"" row)
    if(row EQUAL -1)
        message(FATAL_ERROR "${name}: no manifest row with the pinned sha256")
    endif()
    if(name MATCHES "prompt")
        foreach(slot BRIEF FORMAT EXAMPLE)
            string(FIND "${lf}" "<<${slot}>>" at)
            if(at EQUAL -1)
                message(FATAL_ERROR "${name}: no <<${slot}>> slot")
            endif()
        endforeach()
    endif()
    if(name MATCHES "example")
        string(REGEX MATCH "0a$" lastlf "${hex}")
        if(lastlf)
            message(FATAL_ERROR "${name}: ends with an LF; the pin is the send form (stripped)")
        endif()
    endif()
    if(name MATCHES "twist" AND NOT lf MATCHES "^ONE TWIST FOR THIS SONG\n.*THE IDEA wins\.\n\n$")
        message(FATAL_ERROR "${name}: not a twist block as inserted (marker line, text, blank line)")
    endif()
    set(text_${name} "${lf}")
endforeach()
set(frame_old "The brief is a starting point, not a cage. Keep its tempo world, its colour and its surprise; everything else is yours.")
set(frame_new "The surprise and the ending are binding, and so are tempo, metre, tuning and the lanes in front. All the rest is a starting point, not a cage. The hook notes are only a seed. If they open with a note, its upper neighbour and back, give the hook a different opening. Where the form names a section of 8 bars or more, something audible changes at least every four bars inside it.")
string(REPLACE "${frame_old}" "${frame_new}" pool "${text_harness-industrial-prompt.md}")
if(pool STREQUAL "${text_harness-industrial-prompt.md}" OR NOT pool STREQUAL "${text_harness-industrial-prompt-pool.md}")
    message(FATAL_ERROR "the industrial pool template is not the source template with the frame line swapped")
endif()
message("factory_harness: OK (10/10 pinned)")
