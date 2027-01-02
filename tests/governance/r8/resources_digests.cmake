# MG-1018 (Round 8 F07-1, R8F07-AC01) CTest governance.r8_resources_digests.
#   cmake -DREPO=<repo root> -DGEN=<build>/src/generated -P resources_digests.cmake
# Independent oracle: the 18 SHA-256 values below were taken by hand from the Git blob bytes of the files before they
# moved out of docs/ (git show <rev>:<old path> | sha256sum at 1334e4b3b); they are never read from
# resources/MANIFEST.json. Each moved file, with CRLF folded to LF, must still have its digest.
# Re-pinned since the move (lead ruling, fix round 1, 2026-12-14): resources/ux/ia-catalogue.json gained the item for
# MG-3549's Edit > Tuning menu action (action:actionSongTuning); its digest is that of the file with the item. The
# determinism pin keeps the earlier version's value (the catalogue as moved, before that item):
#   36b37f3f5d6bccea52753a4b85a8aa7f0d2e36564c2974a20dd590970a34df81
# Re-pinned again (fix round 2, 2026-12-14): the items of three dialogs that the UX inventory now finds, MG-3549's Tuning
# (dialog:QInputDialog:Tuning) and the roll's Add a drum row and Set velocity (MG-1503, MG-1556). Earlier value, with the
# Tuning action item only:
#   728471a2c9880b17ece9010edc1ff23fa054a22bea556d231c8958a4f88fd69f
# Re-pinned again for MG-3591: the catalogue gained File > Export MIDI file (action:actionExportPlannedMidi). Earlier
# value, with the three dialogs of fix round 2:
#   7c5f3aba729f234f2d410922622dbf28aee59d31deca46466a7cd00045d6a166
# Re-pinned again for MG-3591 (gate 2 fix): the items of the Export MIDI file save and choices dialogs
# (dialog:QFileDialog:Export MIDI file, dialog:QDialog). Earlier value, with File > Export MIDI file only:
#   1d6783265d65dadd7b7fce42d52947c9a751cbc57b0006ba2ff4f451dc40497d
# Re-pinned for MG-3588/3589/3590 with MG-3591 (proof D merge): the AI verbs and Kept candidates tabs and the Claude
# Code send preview item (dialog:CliSendPreviewDialog). Earlier value, with the Export MIDI file dialogs of gate 2:
#   215fee4fba0bcdd75dd0ad781e99cca15a6e4e082a12ad7f656171fa12b3b685
# Re-pinned for MG-3661 with MG-3665 (integration): the Make a batch of songs dialog (dialog:FactoryAskView), the Song
# factory tab (tab:dockComposer/song_factory) and its Run folder and "A factory run is going" dialogs. Earlier value,
# with the AI verbs and Kept candidates tabs:
#   e593906019dc06e64778d9ee90dd1edf3c6381fbbeaac8cd259fe6344bcfda4f
# Re-pinned for MG-1414 (G027): the Album dock (dock:dockAlbum, View > Panels > Album, Arrange page, professional
# level). Earlier value, with the Make a batch of songs dialog:
#   ea49acaae5d9fab3f91b9983fa0e2fbe578688aecda70dea9c21f15000c4f13c
# Re-pinned for MG-1596 (G025): the Album loop tab of the Roles dock (tab:dockRoles/album_loop). Earlier value, with
# the Album dock:
#   619b568d1900dd27610c4d3793b6fc2f2ab490b87e9a89d962919a411e17f619
# Re-pinned for MG-1573: the Transport > Count-in submenu (menu:Transport/Count-in). Earlier value, with the Album loop
# tab:
#   b09e102381441c20dd03e6608e2618b2842391035fbc0f432dccd71ae08f2f34
# Re-pinned for MG-2211: View > Go > Previous view and Next view. Earlier value, with the Count-in submenu:
#   0e589ec054a3b9f5049e4ee445debb07255efe808bd5c5ff9b6497f61e9bdf5c
# Re-pinned for batch E, MG-3794: the Finding audition dock. Earlier value of resources/ux/ia-catalogue.json:
#   21d50573a286c9fff4d1b4d986c08d0f8804e1346a056e28c5e49e006982cffb
# Re-pinned for Wave 1 batch E (import preview dialog in the information catalogue). Earlier value of resources/ux/ia-catalogue.json:
#   e26623fd6d3019796ba298c23f2e56bb2378c9b86b56e67922db303933dd8dbf
# Re-pinned for Wave 1 batch E. Earlier value of resources/ux/ia-catalogue.json:
#   8273739c0a97df662195fcadf5a36523a91964f2a8912cb4a4748d1b3857d23c
# Re-pinned for batch E, feat/g-originality-2. Earlier value of resources/ux/ia-catalogue.json:
#   d6a791a05157d918ee71471356900c360447ab63720e6d86631a8e8f6071e548
# Re-pinned for batch H, feat/g-open-points. Earlier value of resources/ux/ia-catalogue.json:
#   0978296bb374de5e1e95abcc03bec40962858f8e09434e3d223c80acae2f5631
# Re-pinned for MG-3815: Edit > Restore version has the key Ctrl+Alt+R. Earlier value of resources/ux/ia-catalogue.json:
#   a40cdf6e20b3f0931e3d3ae49323c1ab381309b151b8e8b5f81e7b16f0362db5
# Re-pinned for batch K, feat/g-musician-tools. Earlier value of resources/ux/ia-catalogue.json:
#   e0181d823dd49e5a0c7a05017388a482e4a9c2c3640359379d864d33e8fe7497
# Re-pinned for Batch K: View-menu access keys (sound cues E, Reset layout T). Earlier value of resources/ux/ia-catalogue.json:
#   f28946ee7736213aa6e3c9a830040954667a5cde510c26ca8ae4b70720ae9723
# Re-pinned for MG-4123: Edit > Fit words to melody (action:actionFitLyric, Alt+E, W) and its dialog
# (dialog:LyricFitDialog). Earlier value of resources/ux/ia-catalogue.json:
#   d7db354aa6f18ca22bc7d7759dd9117ad12b4da75eaabb2ece4e69b82538087c
# Re-pinned for MG-4341: Edit > Private parts (action:actionPrivateParts, Alt+E, I) and its dialog (dialog:PrivateMarksDialog).
# with the other rows that came to main and to gate 2 since then. Earlier value of resources/ux/ia-catalogue.json:
#   f0830c6df6456c88336b66c08b473ddc9fd765f358accbce857fcb9781922f4a
# Re-pinned for MG-4802: Generate > Kept AI plans (action:actionKeptPlans, Alt+G, K) and its window (dialog:KeptPlansWindow).
# Earlier value of resources/ux/ia-catalogue.json:
#   e87500d61da9a981c655af44323f920a367be8719784d943862b3b7542c1e0e7
# Re-pinned for MG-4843: Generate > Use the composed song (action:actionUseComposedSong, Alt+G, U). Earlier value:
#   b20a7044fa24f4979d856752fb9c8242f6b5f516e7e70bfe7d988b071fd371d1
# Re-pinned for MG-2422, MG-4850 and MG-4866: menu and window letters as the windows have them; the closing question "A factory run is
# going" is gone. Earlier value:
#   285205fb9ea1879f7ce3f075b2006e8fd8aa2fccb42db54d20ca3307f77c4429
# Re-pinned: the settings window covers the window that chooses the folder for new songs (Settings > Advanced, MG-5250). Earlier value of resources/ux/ia-catalogue.json:
#   46ad58783ff88e5406726b4d5be9f0a3eb9e2ea24186c7868b683b4ea58c935d
# Re-pinned: AI setup covers the question "Start a new count" and Compose covers the notice "Compose with Claude" (MG-5309). Earlier value of resources/ux/ia-catalogue.json:
#   db85eacb705cb15c0d54ba31a0aea7ab6ef48cb90a805c7f0e4825facba6e47f
# Re-pinned: the Compose with AI tab covers its question "Start generation" (MG-4871). Earlier value of resources/ux/ia-catalogue.json:
#   c68ea6ee8f39868920d28a76b075c3f1071840edd2b53e09bec9c0c98780d548
# Re-pinned: the window Merge from branch covers its question of the same name (MG-5350). Earlier value of resources/ux/ia-catalogue.json:
#   9cc7616c74064593c5d3e669993c1fd3f51f8dc4216661979b0be27b28fe94ef
# Re-pinned: Tools > Claude Code replies and its window (MG-4903). Earlier value of resources/ux/ia-catalogue.json:
#   d53f54e80c73f7a6c1f42a36a7888c0017c5973e764ad7391fd03a0b8a513ff3
# Re-pinned: the Provider studio covers its question "Is this the same Claude account?" (MG-1302, found by the short check of gate 39). Earlier value of resources/ux/ia-catalogue.json:
#   928bda8b9c7c23f2f450d0fbcaeb94895ac1a11c965e0dba7ce35ac43d94b906
# Re-pinned: the File menu actions Salvage Damaged Song and Salvage Report (MG-5385). Earlier value of resources/ux/ia-catalogue.json:
#   d0703c386c4a37db369f4f7e28d1d208df9447988b8c683106eb82d7a3f6fa82
# Re-pinned: five dialogs covered by their menu commands (Promote candidate, Salvage Damaged Song, Salvage Report, Compose). Earlier value of resources/ux/ia-catalogue.json:
#   8f827cdb6a3e7c83040e82f7e9a7d6f54b94c7f169e9cd046a113fafb681ca2c
# Then the sources the product configure generated (GEN) must embed exactly the working-copy bytes of each file, with the icons in file-name
# order. Reads files only.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO GEN)
    if(NOT ${v})
        message(FATAL_ERROR "r8_resources_digests: ${v} is required")
    endif()
endforeach()
set(want
    "resources/design/tokens.json=6c0a4248de316025df8084aff3812aff299e2b73b7c12d5c89f537818eb1a093"
    "resources/design/icons/accepted.svg=c4c29cd92e8c19eeb248fc05149941967415c5aa9278cc8105457cc40465e9f7"
    "resources/design/icons/alternative.svg=5d7066f11a5ad2ebb1824ff03282547503c0272c47f63e46f67207a8f9d47aa7"
    "resources/design/icons/draft.svg=7b5af6da60dcaff995c3f50dfc0f6017ede29f1d03be1f34c7e42d1ba6e77d30"
    "resources/design/icons/lock.svg=d6e896b49be766c912fab1e9734ca1b1f374e4ee9156ea706e9c502f7ac01e30"
    "resources/design/icons/loop.svg=ede90d197759c9c6995e32bdfa5eef80809591b771a2cb9426a905d736f4edc2"
    "resources/design/icons/not-saved.svg=b60c3a8bd252a1f07ec9479aff903d11fb6a96910fee2cc5b4399bb826e4160d"
    "resources/design/icons/offline.svg=ca974f346cf70c6369c1e6f093fa3061a31d68e76cb787a38429bdec140b4bb5"
    "resources/design/icons/play.svg=c55cdbe84e5e6c1773a82d7c2600e06557e1a73865a676a2a0a550d83e3b1f5e"
    "resources/design/icons/proposal.svg=53d48330593c5ee704b4c3b5ca951e022280949a2d23ec28f1dc95bdb0ae1f70"
    "resources/design/icons/save-failed.svg=efa64ca91e7b2fcc54050e790f451476198dab36db5c5967cf2e4f6be56966bd"
    "resources/design/icons/saved.svg=9d926eb0fbcc7fffcefd3fb61e0cb27635375df20736a052763b47dd1a8425c7"
    "resources/design/icons/saving.svg=f19bb2349f2da46c1a06197eafd12d21d91ecbe6b5f440e24b252d7a983dc819"
    "resources/design/icons/search.svg=a555b0ff447e6e167c4b65ef477ca982dd931e3acfc6042a07f3b5ee16e9d9b6"
    "resources/design/icons/stop.svg=b301da4651f8b0ed0d089343e2fc74ef9ff9d5ee17d3ad9cbbce224a3598f0eb"
    "resources/design/icons/task.svg=13e81e20dc747eb31378a55d35ee3432b9fe4eb0f4ac5730293b2e7dcb9a8b53"
    "resources/design/icons/uncertain.svg=2a8415d7621f8716ef0437d65b7100acdc2987e43f3b2b6fe0a2ff0690b5a98e"
    "resources/ux/ia-catalogue.json=cd7fa2fb0847fd6ec86151ee9d9aaf786ea84ae2a72fc980f829dcdd29a3d452")
set(bad "")
set(equal 0)
foreach(pair IN LISTS want)
    string(REPLACE "=" ";" pair "${pair}")
    list(GET pair 0 rel)
    list(GET pair 1 sha)
    if(NOT EXISTS "${REPO}/${rel}")
        list(APPEND bad "missing ${rel}")
        continue()
    endif()
    file(READ "${REPO}/${rel}" content)
    string(REPLACE "\r\n" "\n" content "${content}")
    string(SHA256 got "${content}")
    if(got STREQUAL sha)
        math(EXPR equal "${equal} + 1")
    else()
        list(APPEND bad "digest of ${rel} is ${got}, want ${sha}")
    endif()
endforeach()

function(bytes_of file out)
    file(READ "${file}" hex HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," b "${hex}")
    string(LENGTH "${hex}" n)
    math(EXPR n "${n} / 2")
    set(${out} "${b}" PARENT_SCOPE)
    set(${out}_len "${n}" PARENT_SCOPE)
endfunction()
set(embedded 0)
foreach(spec "design_tokens_embedded.cpp=resources/design/tokens.json=kDesignTokens"
             "ia_catalogue_embedded.cpp=resources/ux/ia-catalogue.json=kIaCatalogue")
    string(REPLACE "=" ";" spec "${spec}")
    list(GET spec 0 gen)
    list(GET spec 1 rel)
    list(GET spec 2 sym)
    file(READ "${GEN}/${gen}" text)
    bytes_of("${REPO}/${rel}" b)
    string(FIND "${text}" "${sym}[] = {${b}};" at)
    string(FIND "${text}" "${sym}Size = ${b_len};" at2)
    if(at EQUAL -1 OR at2 EQUAL -1)
        list(APPEND bad "${gen} does not embed the bytes of ${rel}")
    else()
        math(EXPR embedded "${embedded} + 1")
    endif()
endforeach()
file(READ "${GEN}/design_icons_embedded.cpp" text)
set(i 0)
foreach(pair IN LISTS want)
    if(NOT pair MATCHES "^resources/design/icons/([^=]+)=")
        continue()
    endif()
    set(name "${CMAKE_MATCH_1}")
    bytes_of("${REPO}/resources/design/icons/${name}" b)
    string(FIND "${text}" "kIcon${i}[] = {${b}};" at)
    string(FIND "${text}" "{\"${name}\", kIcon${i}, ${b_len}}," at2)
    if(at EQUAL -1 OR at2 EQUAL -1)
        list(APPEND bad "design_icons_embedded.cpp entry ${i} is not ${name} with its bytes")
    else()
        math(EXPR embedded "${embedded} + 1")
    endif()
    math(EXPR i "${i} + 1")
endforeach()
string(FIND "${text}" "kEmbeddedIconCount = 16;" at)
if(at EQUAL -1)
    list(APPEND bad "design_icons_embedded.cpp does not hold 16 icons")
endif()
if(bad)
    list(JOIN bad "\n" text)
    message(FATAL_ERROR "r8_resources_digests: FAILED\n${text}")
endif()
message(STATUS "r8_resources_digests: OK (${equal}/18 digests equal, ${embedded}/18 embedded byte-for-byte)")
