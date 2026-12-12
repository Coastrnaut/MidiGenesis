// MG-251 arrangement template catalog. Each new template is a compact section specification
// "label:bars:energy:ROLES" (role letters D drums, B bass, K piano, C chords, P pad, S strings, A arpeggio,
// G guitar, L lead, W winds, R brass, X percussion) with a metre, a nominal quarter-note tempo and a declared
// duration window that the catalog validator checks against the computed length. Forms are generic, widely taught
// conventions (sources: research register ids or "general practice convention"); no song-specific structure.
#include "midigenesis/generators/arrangement_templates.h"
#include "midigenesis/core/portable_math.h"  // MG-1246

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>

namespace mg::gen {

namespace {

struct Row {
    const char* id;
    const char* name;
    const char* family;
    std::vector<std::string> aliases;
    int num, den;
    double tempo, lo, hi;
    const char* sections;
    const char* description;
    const char* sources;
};

// clang-format off
const std::vector<Row>& rows() {
    static const std::vector<Row> r = {
        {"song_radio_single", "Radio single", "song", {"radio_edit_song"}, 4, 4, 116, 3, 4,
         "intro:4:0.3:DBKG,verse1:16:0.5:DBKGL,prechorus1:8:0.65:DBKGLP,chorus1:16:0.8:DBKGLPS,verse2:16:0.5:DBKGL,prechorus2:8:0.65:DBKGLP,chorus2:16:0.85:DBKGLPS,bridge:8:0.55:BKPL,chorus3:16:0.95:DBKGLPS,outro:4:0.3:KP",
         "Verse, pre-chorus and chorus twice, a bridge and a final lifted chorus.", "S017"},
        {"song_extended_single", "Extended single", "song", {"album_version"}, 4, 4, 108, 4.5, 6,
         "intro:8:0.3:KP,verse1:16:0.45:DBKL,prechorus1:8:0.6:DBKLP,chorus1:16:0.8:DBKGLPS,verse2:16:0.5:DBKGL,prechorus2:8:0.65:DBKGLP,chorus2:16:0.85:DBKGLPS,solo:16:0.75:DBKGL,bridge:8:0.5:BKP,chorus3:16:0.95:DBKGLPS,chorus4:16:0.9:DBKGLPS,outro:8:0.25:KP",
         "Album-length song with an instrumental solo and a doubled final chorus.", "general practice convention"},
        {"song_ballad", "Ballad", "song", {"slow_ballad"}, 4, 4, 72, 3.5, 5,
         "intro:4:0.2:K,verse1:8:0.35:KL,verse2:8:0.4:BKL,chorus1:8:0.6:BKLS,verse3:8:0.45:BKLS,chorus2:8:0.7:DBKLS,bridge:8:0.55:BKS,chorus3:8:0.85:DBKLSP,outro:4:0.2:K",
         "Slow song growing from piano alone to full strings and drums by the last chorus.", "general practice convention"},
        {"song_aaba", "AABA song", "song", {"thirty_two_bar_song"}, 4, 4, 120, 2, 3,
         "intro:4:0.3:BK,a1:8:0.5:DBKL,a2:8:0.55:DBKL,b:8:0.65:DBKLS,a3:8:0.6:DBKL,a4:8:0.55:DBKL,a5:8:0.6:DBKL,b2:8:0.7:DBKLS,a6:8:0.65:DBKL,tag:4:0.4:BKL",
         "Two 32-bar AABA choruses with an intro and a tag ending.", "S049"},
        {"song_verse_chorus_short", "Short verse-chorus", "song", {"short_song"}, 4, 4, 124, 1.5, 2.5,
         "intro:4:0.3:DBG,verse1:8:0.5:DBGL,chorus1:8:0.8:DBGLC,verse2:8:0.55:DBGL,chorus2:8:0.85:DBGLC,chorus3:8:0.9:DBGLC,outro:4:0.3:BG",
         "Compact verse-chorus song with eight-bar sections.", "general practice convention"},
        {"song_jingle", "Jingle", "song", {"sixty_second_spot"}, 4, 4, 128, 1, 1.3,
         "hook1:8:0.7:DBKL,verse:16:0.55:DBKL,hook2:8:0.85:DBKLP,button:2:0.6:DBKL",
         "One-minute spot: hook, short verse, hook and a two-bar button ending.", "general practice convention"},
        {"song_strophic", "Strophic song", "song", {"aaa_song"}, 4, 4, 96, 3, 4.5,
         "intro:4:0.3:G,strophe1:16:0.5:GBL,strophe2:16:0.5:GBL,strophe3:16:0.5:GBL,strophe4:16:0.5:GBL,strophe5:16:0.5:GBL,outro:4:0.3:G",
         "Five strophes of the same 16-bar music framed by a short intro and outro.", "general practice convention"},
        {"song_waltz_ballad", "Waltz ballad", "song", {"three_four_ballad"}, 3, 4, 90, 3, 4.5,
         "intro:8:0.3:K,verse1:16:0.45:BKL,chorus1:16:0.7:BKLS,verse2:16:0.5:BKL,chorus2:16:0.75:BKLS,bridge:8:0.55:KS,chorus3:16:0.85:DBKLS,outro:8:0.25:K",
         "Triple-metre song with sixteen-bar verse and chorus.", "general practice convention"},
        {"song_six_eight_ballad", "Compound ballad", "song", {"six_eight_ballad"}, 6, 8, 60, 3, 4.5,
         "intro:4:0.25:G,verse1:8:0.4:BGL,chorus1:8:0.65:BGLS,verse2:8:0.45:BGL,chorus2:8:0.7:DBGLS,bridge:8:0.55:GS,chorus3:8:0.85:DBGLS,chorus4:8:0.8:DBGLS,outro:4:0.25:G",
         "6/8 ballad in eight-bar sections with a doubled closing chorus.", "general practice convention"},
        {"song_rock_anthem", "Rock anthem", "song", {"arena_rock_form"}, 4, 4, 132, 3.5, 4.5,
         "intro:8:0.6:DBG,verse1:16:0.55:DBGL,chorus1:16:0.85:DBGLC,verse2:16:0.6:DBGL,chorus2:16:0.9:DBGLC,solo:16:0.9:DBGL,breakdown:8:0.4:DG,chorus3:16:1.0:DBGLC,outro:8:0.7:DBG",
         "Guitar-driven form with a solo, a drum breakdown and a climactic last chorus.", "general practice convention"},
        {"song_punk_short", "Fast short song", "song", {"two_minute_punk"}, 2, 4, 180, 1, 1.5,
         "intro:8:0.8:DBG,verse1:16:0.8:DBGL,chorus1:16:0.95:DBGL,verse2:16:0.8:DBGL,chorus2:16:0.95:DBGL,break:8:0.6:DG,chorus3:16:1.0:DBGL,end:4:0.9:DBG",
         "Fast duple-metre song with full energy throughout and a short break.", "general practice convention"},
        {"song_key_lift", "Ballad with final lift", "song", {"power_ballad"}, 4, 4, 76, 4.5, 6,
         "intro:8:0.2:K,verse1:16:0.35:KL,chorus1:8:0.6:BKLS,verse2:16:0.45:BKLS,chorus2:8:0.7:DBKLS,bridge:8:0.6:DBKS,solo:8:0.75:DBKGL,lift:8:0.9:DBKGLS,chorus3:8:1.0:DBKGLS,outro:8:0.3:KS",
         "Slow build to a lifted final chorus (a key change is a performance choice, not encoded).", "general practice convention"},
        {"song_blues_twelve", "Twelve-bar blues song", "song", {"blues_song"}, 4, 4, 100, 3, 4.5,
         "intro:4:0.4:DBG,chorus1:12:0.6:DBGKL,chorus2:12:0.6:DBGKL,chorus3:12:0.6:DBGKL,chorus4:12:0.6:DBGKL,solo1:12:0.8:DBGK,solo2:12:0.85:DBGK,chorus5:12:0.7:DBGKL,outro:4:0.4:DBG",
         "Twelve-bar choruses with two instrumental choruses before the last sung one.", "general practice convention"},
        {"song_gospel_call", "Call-and-response shout", "song", {"shout_song"}, 12, 8, 72, 3, 4.5,
         "intro:2:0.4:KB,call1:8:0.55:DBKL,response1:8:0.65:DBKLW,call2:8:0.6:DBKL,response2:8:0.7:DBKLW,vamp:8:0.85:DBKLW,shout:8:1.0:DBKLWR,outro:2:0.4:KB",
         "12/8 call-and-response sections building to a vamp and shout chorus.", "general practice convention"},
        {"song_acoustic_session", "Acoustic session song", "song", {"unplugged_form"}, 4, 4, 88, 3, 4,
         "intro:4:0.25:G,verse1:16:0.4:GL,chorus1:8:0.6:GLB,verse2:16:0.45:GLB,chorus2:8:0.65:GLBX,instrumental:8:0.55:GBW,chorus3:8:0.7:GLBX,outro:4:0.25:G",
         "Guitar song with a short instrumental break and hand percussion in later choruses.", "general practice convention"},
        {"song_double_chorus", "Double-chorus pop", "song", {"post_chorus_form"}, 4, 4, 120, 2.5, 3.5,
         "intro:4:0.4:DBA,verse1:8:0.5:DBAL,prechorus1:4:0.65:DBALP,chorus1:8:0.85:DBALPC,postchorus1:8:0.9:DBAC,verse2:8:0.55:DBAL,prechorus2:4:0.7:DBALP,chorus2:8:0.9:DBALPC,postchorus2:8:0.95:DBAC,bridge:8:0.5:BAP,chorus3:8:1.0:DBALPC,postchorus3:8:0.9:DBAC,outro:4:0.3:AP",
         "Chorus followed by a wordless post-chorus hook each time.", "general practice convention"},
        {"dance_club_extended", "Club extended mix", "dance", {"extended_mix"}, 4, 4, 124, 5.5, 7,
         "intro:32:0.4:DB,build1:16:0.6:DBA,drop1:32:0.9:DBACL,breakdown:16:0.35:PA,build2:16:0.65:DBAP,drop2:32:0.95:DBACLP,outro:32:0.4:DB",
         "DJ-friendly long intro and outro around two drops.", "S020"},
        {"dance_radio_edit", "Dance radio edit", "dance", {"dance_short_edit"}, 4, 4, 126, 3, 4,
         "intro:8:0.4:DB,build1:8:0.6:DBA,drop1:16:0.9:DBACL,breakdown:16:0.35:PL,build2:8:0.7:DBAP,drop2:32:0.95:DBACLP,outro:16:0.4:DB",
         "Shortened club structure for broadcast length.", "S020"},
        {"dance_dj_tool", "DJ tool", "dance", {"mix_tool"}, 4, 4, 126, 7, 9,
         "intro:64:0.4:D,groove1:64:0.6:DB,peak:32:0.8:DBA,groove2:64:0.6:DB,outro:32:0.4:D",
         "Percussive mix tool with very long rhythm-only intro and outro for beat matching.", "general practice convention"},
        {"dance_trance_epic", "Epic trance", "dance", {"trance_long"}, 4, 4, 138, 6.5, 8,
         "intro:32:0.4:DB,build1:32:0.6:DBA,theme:32:0.8:DBALP,breakdown:32:0.3:PSL,build2:16:0.7:DBAP,climax:64:1.0:DBALPS,outro:32:0.35:DB",
         "Long-form trance with an extended melodic breakdown and a 64-bar climax.", "general practice convention"},
        {"dance_progressive_journey", "Progressive journey", "dance", {"progressive_long"}, 4, 4, 122, 10, 12,
         "intro:32:0.3:D,layer1:32:0.45:DB,layer2:32:0.55:DBA,peak1:32:0.75:DBAP,valley:32:0.35:PA,layer3:32:0.6:DBAP,peak2:64:0.9:DBAPL,release:32:0.5:DBP,outro:32:0.3:D",
         "Slow layering in 32-bar steps with two peaks and a quiet valley.", "general practice convention"},
        {"dance_dnb", "Drum and bass form", "dance", {"dnb_form"}, 4, 4, 174, 4.5, 6,
         "intro:32:0.4:DP,drop1:64:0.95:DBPL,breakdown:32:0.3:PL,build:16:0.7:DBP,drop2:64:1.0:DBPL,outro:32:0.4:DP",
         "Long intro for mixing, two 64-bar drops around a breakdown.", "general practice convention"},
        {"dance_halftime", "Half-time bass form", "dance", {"halftime_form"}, 4, 4, 140, 3.5, 4.5,
         "intro:16:0.4:DP,build1:8:0.65:DBA,drop1:32:0.95:DBAL,breakdown:16:0.35:PL,build2:8:0.7:DBA,drop2:32:1.0:DBAL,outro:16:0.4:DP",
         "Build-drop pairs at a fast tempo felt in half time.", "general practice convention"},
        {"dance_two_step", "Two-step garage form", "dance", {"garage_form"}, 4, 4, 132, 3.5, 4.5,
         "intro:16:0.4:DB,verse1:16:0.55:DBCL,chorus1:16:0.8:DBCLP,verse2:16:0.55:DBCL,chorus2:16:0.85:DBCLP,dub:16:0.6:DB,chorus3:16:0.85:DBCLP,outro:16:0.4:DB",
         "Song-structured club form with an instrumental dub section.", "S020"},
        {"dance_techno_hypnotic", "Hypnotic techno", "dance", {"techno_long"}, 4, 4, 130, 7, 9,
         "intro:32:0.4:D,groove1:64:0.6:DB,tension:32:0.75:DBA,peak:64:0.85:DBAX,release:32:0.5:DB,outro:32:0.35:D",
         "Repetitive form evolving by layering over long 32- and 64-bar blocks.", "general practice convention"},
        {"dance_minimal_long", "Minimal long-form", "dance", {"minimal_extended"}, 4, 4, 124, 14, 16,
         "intro:64:0.35:D,phase1:96:0.55:DBX,phase2:96:0.55:DBX,phase3:96:0.55:DBX,peak:64:0.7:DBXA,outro:64:0.35:D",
         "Very long minimal piece changing one layer at a time over 96-bar phases.", "S059"},
        {"dance_house", "House form", "dance", {"house_form"}, 4, 4, 124, 5.5, 7,
         "intro:32:0.4:DB,groove1:32:0.6:DBC,vocal_hook:32:0.8:DBCLP,breakdown:16:0.35:PC,groove2:32:0.75:DBCL,hook2:32:0.85:DBCLP,outro:32:0.4:DB",
         "Groove-based house arrangement with hook sections and a breakdown.", "S020"},
        {"dance_breakbeat", "Breakbeat form", "dance", {"breaks_form"}, 4, 4, 132, 4.5, 6,
         "intro:16:0.4:DG,verse1:32:0.6:DBGL,peak1:32:0.85:DBGLP,breakdown:16:0.35:PL,verse2:32:0.65:DBGL,peak2:32:0.9:DBGLP,outro:16:0.4:DG",
         "Breakbeat arrangement with 32-bar sections.", "S021"},
        {"dance_electro", "Electro form", "dance", {"electro_form"}, 4, 4, 126, 5, 6,
         "intro:16:0.45:DA,a1:32:0.65:DBAL,b1:16:0.8:DBALP,a2:32:0.7:DBAL,b2:16:0.85:DBALP,break:16:0.4:A,a3:32:0.75:DBAL,outro:16:0.4:DA",
         "Riff-based electro with alternating A and B sections.", "general practice convention"},
        {"dance_chiptune_loop", "Chiptune loop", "dance", {"game_loop_8bit"}, 4, 4, 150, 1.5, 2.5,
         "intro:4:0.5:DA,a1:16:0.7:DBAL,b1:16:0.75:DBAL,a2:16:0.8:DBAL,b2:16:0.85:DBAL,ending:4:0.6:DAL",
         "Looping AB AB form typical of game music, with a short ending.", "general practice convention"},
        {"dance_synthwave", "Synthwave form", "dance", {"retro_synth_form"}, 4, 4, 100, 5.5, 6.5,
         "intro:16:0.4:DAP,verse1:16:0.55:DBAPL,chorus1:16:0.8:DBAPLC,interlude:8:0.5:AP,verse2:16:0.6:DBAPL,chorus2:16:0.85:DBAPLC,solo:16:0.8:DBAPL,chorus3:16:0.9:DBAPLC,chorus4:16:0.85:DBAPLC,outro:16:0.3:AP",
         "Synth-pop form with a long intro, an instrumental interlude and solo, and a doubled final chorus.", "general practice convention"},
        {"dance_downtempo", "Downtempo form", "dance", {"chill_form"}, 4, 4, 92, 4.5, 6,
         "intro:16:0.3:PK,groove1:16:0.45:DBPK,theme1:16:0.6:DBPKL,interlude:8:0.35:PK,groove2:16:0.5:DBPK,theme2:16:0.65:DBPKL,outro:16:0.3:PK",
         "Relaxed groove and theme pairs with a short interlude.", "general practice convention"},
        {"dance_trip_hop", "Trip-hop form", "dance", {"trip_hop_form"}, 4, 4, 80, 5, 6,
         "intro:16:0.3:DS,verse1:16:0.5:DBSL,hook1:8:0.7:DBSLP,interlude1:8:0.35:SP,verse2:16:0.55:DBSL,hook2:8:0.75:DBSLP,instrumental:16:0.6:DBSP,hook3:8:0.8:DBSLP,outro:16:0.25:S",
         "Slow song-form with short hooks, an interlude and an instrumental section; strings from the intro.", "general practice convention"},
        {"dance_ambient_techno", "Ambient techno", "dance", {"ambient_techno_form"}, 4, 4, 118, 9, 11,
         "intro:32:0.3:P,pulse1:64:0.5:DP,theme:64:0.65:DBPL,drift:64:0.4:PA,pulse2:64:0.6:DBPA,outro:32:0.3:P",
         "Beatless intro and outro around long pulsing sections.", "general practice convention"},
        {"jazz_aaba_choruses", "AABA with solos", "jazz", {"standard_aaba_blowing"}, 4, 4, 160, 3.5, 5,
         "intro:8:0.4:BK,head1:32:0.55:DBKL,solo1:32:0.7:DBKL,solo2:32:0.75:DBKL,solo3:32:0.7:DBK,head2:32:0.6:DBKL,tag:8:0.45:DBKL",
         "Head, three 32-bar solo choruses, head and tag.", "S049"},
        {"jazz_blues_choruses", "Blues choruses", "jazz", {"jazz_blues_blowing"}, 4, 4, 140, 3, 4.5,
         "intro:4:0.4:BK,head1:12:0.55:DBKL,head2:12:0.55:DBKL,solo1:12:0.75:DBKL,solo2:12:0.75:DBKL,solo3:12:0.75:DBKL,solo4:12:0.75:DBKL,solo5:12:0.75:DBKL,solo6:12:0.75:DBKL,head3:12:0.6:DBKL,head4:12:0.6:DBKL,ending:4:0.4:DBK",
         "Twelve-bar head twice, six solo choruses and the head twice.", "S049"},
        {"jazz_rhythm_changes", "Rhythm-changes form", "jazz", {"aaba_fast_blowing"}, 4, 4, 200, 2.5, 3.5,
         "head1:32:0.6:DBKL,solo1:32:0.75:DBKL,solo2:32:0.8:DBKL,trades:32:0.85:DBKL,head2:32:0.65:DBKL",
         "Fast 32-bar AABA choruses including a chorus of traded fours.", "S049"},
        {"jazz_modal_vamp", "Modal vamp", "jazz", {"modal_blowing"}, 4, 4, 132, 5, 6.5,
         "intro:16:0.4:BK,head1:32:0.55:DBKL,solo1:64:0.75:DBKL,solo2:32:0.8:DBK,vamp:16:0.6:DBK,head2:32:0.6:DBKL,outro:16:0.35:BK",
         "Long modal solos over vamps framed by the head.", "S049"},
        {"jazz_waltz_form", "Jazz waltz form", "jazz", {"three_four_jazz"}, 3, 4, 160, 2.5, 3.5,
         "intro:8:0.4:BK,head1:32:0.55:DBKL,solo1:32:0.7:DBKL,solo2:32:0.75:DBKL,head2:32:0.6:DBKL,coda:8:0.4:BKL",
         "32-bar choruses in 3/4.", "S049"},
        {"jazz_bossa", "Bossa form", "jazz", {"bossa_form"}, 4, 4, 130, 3, 4,
         "intro:8:0.35:GB,a1:16:0.5:DBGL,b1:16:0.6:DBGL,a2:16:0.55:DBGL,solo:32:0.65:DBGW,a3:16:0.55:DBGL,b2:16:0.6:DBGL,outro:8:0.3:GB",
         "Gentle AB form with an instrumental chorus.", "S021"},
        {"jazz_big_band_shout", "Big-band chart", "jazz", {"shout_chorus_chart"}, 4, 4, 168, 4.5, 6,
         "intro:8:0.5:DBKR,head1:32:0.6:DBKRW,solo1:32:0.7:DBKL,solo2:32:0.75:DBKL,backgrounds:32:0.8:DBKLRW,shout:32:1.0:DBKRW,head2:32:0.7:DBKRW,coda:8:0.85:DBKRW",
         "Head, solos with horn backgrounds, a full-ensemble shout chorus and the head out.", "S049"},
        {"jazz_ballad_form", "Jazz ballad", "jazz", {"rubato_ballad_form"}, 4, 4, 66, 4, 5.5,
         "intro:4:0.2:K,head1:32:0.4:BKL,solo:16:0.5:BKL,head2:16:0.45:BKL,coda:4:0.25:KL",
         "Slow 32-bar ballad with a half-chorus solo and a short coda.", "S049"},
        {"jazz_latin_montuno", "Latin montuno form", "jazz", {"montuno_form"}, 4, 4, 184, 4.5, 6,
         "intro:16:0.5:XBK,head1:32:0.65:XDBKL,montuno1:32:0.8:XDBK,solo1:32:0.8:XDBKL,solo2:32:0.85:XDBKL,montuno2:32:0.9:XDBKR,head2:32:0.7:XDBKL,coda:8:0.6:XDBK",
         "Head, montuno vamps around solos, head out; clave-driven percussion throughout.", "S021"},
        {"jazz_five_four", "Quintuple-metre jazz", "jazz", {"five_four_jazz"}, 5, 4, 168, 3.5, 5,
         "intro:8:0.45:DBK,head1:16:0.6:DBKL,vamp1:16:0.65:DBK,solo1:32:0.75:DBKL,solo2:32:0.8:DBKL,head2:16:0.6:DBKL,vamp2:16:0.5:DBK",
         "Head and vamps in 5/4 (3+2 grouping).", "S021"},
        {"jazz_minor_blues_waltz", "Minor blues waltz", "jazz", {"minor_blues_three_four"}, 3, 4, 168, 2, 3,
         "vamp_intro:8:0.35:BK,head1:12:0.5:DBKL,head2:12:0.5:DBKL,solo1:12:0.75:DBKL,solo2:12:0.75:DBKL,solo3:12:0.75:DBKL,solo4:12:0.75:DBKL,solo5:12:0.75:DBKL,solo6:12:0.75:DBKL,bass_solo:12:0.4:DBK,head3:12:0.6:DBKL,ending:4:0.45:DBK",
         "Minor twelve-bar choruses in 3/4 after a vamp intro, six solo choruses and a quieter bass solo chorus.", "S049"},
        {"jazz_suite", "Jazz suite", "jazz", {"extended_jazz_suite"}, 4, 4, 144, 12, 14.5,
         "overture:32:0.5:DBKLR,movement1:64:0.6:DBKL,interlude1:32:0.35:BK,movement2:96:0.75:DBKLW,interlude2:32:0.4:BKW,movement3:96:0.85:DBKLRW,finale:64:1.0:DBKLRW,coda:16:0.5:DBKR",
         "Multi-movement extended work with interludes and a full-ensemble finale.", "S049"},
        {"classical_sonata_allegro", "Sonata-allegro form", "classical", {"sonata_form"}, 4, 4, 132, 7, 9,
         "introduction:8:0.35:SW,theme1:24:0.6:SWB,transition:16:0.7:SWBR,theme2:24:0.55:SWB,closing:16:0.65:SWB,exposition_repeat:80:0.6:SWB,development:48:0.85:SWBR,retransition:8:0.7:SWB,recap_theme1:24:0.65:SWB,recap_theme2:24:0.6:SWB,coda:16:0.8:SWBR",
         "Exposition (with repeat), development, recapitulation and coda.", "S017"},
        {"classical_rondo", "Rondo", "classical", {"abaca_rondo"}, 2, 4, 120, 2, 3,
         "a1:16:0.6:SWB,b:16:0.5:SWB,a2:16:0.6:SWB,c:32:0.7:SWBR,a3:16:0.65:SWB,b2:16:0.55:SWB,a4:16:0.7:SWB,coda:8:0.75:SWBR",
         "Refrain alternating with contrasting episodes (ABACABA).", "S017"},
        {"classical_minuet_trio", "Minuet and trio form", "classical", {"minuet_form"}, 3, 4, 120, 3, 4.5,
         "minuet_a:8:0.55:SKB,minuet_a_rep:8:0.55:SKB,minuet_b:16:0.6:SKB,minuet_b_rep:16:0.6:SKB,trio_a:8:0.45:SW,trio_a_rep:8:0.45:SW,trio_b:16:0.5:SWB,trio_b_rep:16:0.5:SWB,minuet_da_capo_a:8:0.55:SKB,minuet_da_capo_b:16:0.6:SKB",
         "Rounded binary minuet with repeats, a lighter trio and the minuet da capo.", "S017"},
        {"classical_theme_variations", "Theme and variations", "classical", {"variation_set"}, 4, 4, 96, 7, 8.5,
         "theme:16:0.45:KS,variation1:16:0.55:KSB,variation2:16:0.55:KSB,variation3:16:0.55:KSB,variation4:16:0.55:KSB,variation5:16:0.35:K,variation6:16:0.7:KSBW,variation7:16:0.8:KSBWR,variation8:16:0.6:KS,finale:32:0.9:KSBWR",
         "A sixteen-bar theme followed by eight variations of contrasting texture and a finale.", "S017"},
        {"classical_binary_dance", "Binary dance", "classical", {"binary_form"}, 3, 4, 108, 1.5, 2.5,
         "a:16:0.55:KSB,a_repeat:16:0.55:KSB,b:24:0.65:KSB,b_repeat:24:0.65:KSB",
         "Two repeated halves; the second modulates back to the tonic.", "S017"},
        {"classical_ternary_song", "Ternary song form", "classical", {"aba_song_form"}, 4, 4, 84, 2, 3,
         "a1:16:0.45:KSL,b:16:0.6:KSLW,a2:16:0.5:KSL,coda:4:0.3:KS",
         "Lyric ABA with a short coda.", "S017"},
        {"classical_march_trio", "March with trio", "classical", {"march_form"}, 2, 4, 116, 2, 3,
         "intro:4:0.7:DRB,strain1:16:0.75:DRBW,strain1_rep:16:0.75:DRBW,strain2:16:0.8:DRBW,strain2_rep:16:0.8:DRBW,trio:32:0.55:DRBW,break:8:0.9:DR,trio_final:32:0.95:DRBWL",
         "Two repeated strains, a lyrical trio, a percussive break and a full final trio.", "general practice convention"},
        {"classical_nocturne", "Nocturne form", "classical", {"night_piece_form"}, 12, 8, 58, 4, 5.5,
         "a1:8:0.35:KL,a2:8:0.4:KL,b:12:0.6:KL,a3:8:0.45:KL,coda:4:0.25:K",
         "Slow compound-metre ternary piece for melody and broken-chord accompaniment.", "S017"},
        {"classical_prelude", "Short prelude", "classical", {"prelude_form"}, 4, 4, 88, 1, 1.8,
         "opening:8:0.45:K,sequence:8:0.6:K,climax:4:0.75:K,cadence:4:0.35:K",
         "Single-texture keyboard piece moving from opening through sequence to cadence.", "S017"},
        {"classical_fugue", "Fugue", "classical", {"fugue_form"}, 4, 4, 80, 3, 4.5,
         "exposition:16:0.5:KS,episode1:8:0.55:KS,middle_entry1:12:0.65:KSB,episode2:8:0.6:KS,middle_entry2:12:0.7:KSB,stretto:12:0.85:KSB,pedal:8:0.9:KSB,final_cadence:4:0.6:KSB",
         "Exposition, episodes and middle entries, stretto and a closing pedal point.", "S001"},
        {"classical_chorale", "Chorale", "classical", {"hymn_form"}, 4, 4, 72, 1, 2,
         "phrase1:4:0.5:SB,phrase2:4:0.5:SB,phrase3:4:0.5:SB,phrase4:4:0.5:SB,phrase5:4:0.5:SB,phrase6:4:0.5:SB,phrase7:4:0.5:SB,phrase8:4:0.5:SB",
         "Eight four-bar phrases each ending in a cadence.", "S048"},
        {"classical_passacaglia", "Passacaglia", "classical", {"ground_bass_form"}, 3, 4, 72, 5, 6.5,
         "statement1:8:0.5:BS,statement2:8:0.5:BS,statement3:8:0.5:BS,statement4:8:0.5:BS,variation1:8:0.65:BSW,variation2:8:0.65:BSW,variation3:8:0.65:BSW,variation4:8:0.65:BSW,variation5:8:0.65:BSW,variation6:8:0.65:BSW,variation7:8:0.65:BSW,variation8:8:0.65:BSW,intensification1:8:0.85:BSWR,intensification2:8:0.85:BSWR,intensification3:8:0.85:BSWR,intensification4:8:0.85:BSWR,close:8:0.6:BS",
         "Repeated eight-bar ground in the bass under accumulating variations.", "general practice convention"},
        {"classical_concerto_allegro", "Concerto first movement", "classical", {"concerto_form"}, 4, 4, 120, 8.5, 10,
         "tutti_exposition:32:0.75:SWRB,solo_exposition:48:0.6:KSB,tutti_ritornello1:16:0.8:SWRB,development:64:0.75:KSWB,tutti_ritornello2:16:0.8:SWRB,recapitulation:48:0.65:KSWB,cadenza:24:0.5:K,final_tutti:24:0.95:KSWRB",
         "Orchestral and solo expositions, ritornelli, development, recapitulation, solo cadenza and final tutti.", "S017"},
        {"classical_symphonic_poem", "Symphonic poem", "classical", {"tone_poem"}, 4, 4, 92, 17, 19.5,
         "dawn:32:0.2:SW,theme_a:48:0.5:SWB,journey:64:0.65:SWBR,storm:48:0.95:DSWBR,calm:48:0.3:SW,theme_b:48:0.55:SWBL,struggle:64:0.85:DSWBR,apotheosis:48:1.0:DSWBRL,dusk:32:0.2:SW",
         "Single-movement programmatic arc: dawn, journey, storm, calm, struggle, apotheosis, dusk.", "S062"},
        {"classical_scherzo", "Scherzo and trio", "classical", {"scherzo_form"}, 3, 4, 176, 3.5, 4.5,
         "scherzo_a:32:0.75:SWB,scherzo_b:48:0.8:SWBR,scherzo_a2:32:0.75:SWB,trio:64:0.45:SW,scherzo_da_capo:32:0.8:SWB,coda:16:0.9:SWBR",
         "Fast one-to-a-bar triple metre with a calmer trio and da capo.", "S017"},
        {"classical_gigue", "Gigue", "classical", {"jig_dance_suite"}, 12, 8, 120, 2, 3,
         "a:12:0.6:KS,a_repeat:12:0.6:KS,b:16:0.7:KS,b_repeat:16:0.7:KS",
         "Compound-metre binary dance movement with both halves repeated.", "S017"},
        {"score_trailer_build", "Trailer build", "score", {"trailer_form"}, 4, 4, 120, 2, 3,
         "logo:4:0.2:P,setup:16:0.35:PS,rise1:16:0.55:DPSR,rise2:16:0.75:DPSRB,climax:16:1.0:DPSRBL,button:4:0.5:DR,tag:8:0.3:PS",
         "Three-stage escalation to a climax, a hit button and a quiet tag.", "S062"},
        {"score_underscore_cue", "Underscore cue", "score", {"dialogue_cue"}, 4, 4, 70, 2, 3,
         "enter:8:0.2:P,bed:16:0.3:PS,shift:8:0.4:PSL,bed2:8:0.3:PS,exit:8:0.15:P",
         "Low-energy bed music with one dramatic shift, entering and leaving softly.", "S062"},
        {"score_action_cue", "Action cue", "score", {"chase_cue"}, 7, 8, 150, 2, 3,
         "hit:4:0.9:DRS,ostinato1:16:0.75:DSB,chase1:24:0.9:DSBR,stinger:4:1.0:DRS,ostinato2:16:0.8:DSB,chase2:24:0.95:DSBRL,resolution:8:0.5:SB",
         "Driving 7/8 ostinati and chase sections punctuated by hits and stingers.", "S062"},
        {"score_title_theme", "Title theme", "score", {"main_title"}, 4, 4, 104, 2.5, 3.5,
         "fanfare:8:0.7:RDS,theme_a:16:0.6:SRBL,theme_b:16:0.7:SRBLW,development:16:0.8:DSRBL,theme_a_full:16:0.95:DSRBLW,ending:8:0.8:DSRB",
         "Fanfare, two theme statements, development and a full-orchestra return.", "S062"},
        {"score_suspense", "Suspense cue", "score", {"tension_cue"}, 5, 4, 80, 3, 4,
         "drone:12:0.2:P,pulse:12:0.35:PX,creep:12:0.5:PXS,swell:12:0.7:PXSB,peak:8:0.9:PXSBR,release:8:0.25:P",
         "Rising tension over an irregular 5/4 pulse, peak and sudden release.", "S062"},
        {"score_epic_finale", "Epic finale", "score", {"finale_cue"}, 4, 4, 96, 6.5, 8,
         "prelude:16:0.4:SW,march:32:0.7:DSRB,theme:32:0.8:DSRBL,battle:32:0.95:DSRBLW,lament:16:0.35:SW,triumph:32:1.0:DSRBLW,coda:8:0.6:SR",
         "Large-scale finale: march, theme, battle, lament and triumph.", "S062"},
        {"score_long_suite", "Score suite", "score", {"film_suite"}, 4, 4, 104, 19, 20,
         "opening_titles:32:0.6:DSRBL,home_theme:48:0.4:SWL,departure:48:0.55:SWB,wilderness:64:0.35:PSW,first_conflict:48:0.85:DSRB,romance:48:0.45:SWL,loss:32:0.25:SW,gathering:48:0.65:DSRB,final_battle:64:1.0:DSRBLW,resolution:32:0.4:SWL,end_credits:48:0.6:DSRBL",
         "Twenty-minute concert suite of cues tracing a dramatic arc.", "S062"},
        {"score_montage", "Montage", "score", {"montage_cue"}, 4, 4, 112, 2.5, 3.5,
         "start:8:0.4:KP,layer1:16:0.5:DKP,layer2:16:0.6:DBKP,layer3:16:0.75:DBKPL,peak:16:0.85:DBKPLS,settle:8:0.45:KP",
         "Steadily accumulating layers for a sequence of short scenes.", "general practice convention"},
        {"score_game_exploration", "Exploration loop", "score", {"overworld_loop"}, 3, 4, 96, 3.5, 5,
         "intro:8:0.3:PK,a1:32:0.5:PKLB,b1:32:0.55:PKLBW,a2:32:0.5:PKLB,b2:32:0.6:PKLBW,transition:8:0.4:PK",
         "Loopable AB AB exploration music in triple metre with a loop transition bar group.", "general practice convention"},
        {"score_boss_battle", "Battle loop", "score", {"boss_theme"}, 4, 4, 168, 2.5, 3.5,
         "intro:8:0.8:DRS,phase1:32:0.85:DSRB,phase2:32:0.9:DSRBL,bridge:16:0.7:DSB,phase3:32:1.0:DSRBLW,loop_point:8:0.85:DSRB",
         "Intense three-phase battle loop with a loop-point section.", "general practice convention"},
        {"ambient_arc_long", "Ambient arc", "ambient", {"long_ambient_arc"}, 4, 4, 66, 11, 12.5,
         "emerge:32:0.15:P,drift1:48:0.3:PS,bloom:32:0.55:PSL,drift2:48:0.35:PSA,dissolve:32:0.15:P",
         "Slow arc from silence to a gentle bloom and back.", "S055"},
        {"ambient_drone_long", "Long drone", "ambient", {"drone_twenty"}, 4, 4, 48, 19, 20,
         "emerge:48:0.1:P,hold1:64:0.2:P,overtone:48:0.35:PL,hold2:64:0.25:PS,dissolve:16:0.1:P",
         "Near-static twenty-minute drone with one overtone episode.", "general practice convention"},
        {"ambient_sleep", "Sleep piece", "ambient", {"night_long"}, 4, 4, 56, 17, 19,
         "settle:32:0.25:PK,descent1:64:0.2:PK,descent2:64:0.15:P,deep:64:0.1:P,stillness:28:0.05:P",
         "Monotonically decreasing energy over eighteen minutes.", "general practice convention"},
        {"ambient_generative", "Generative ambient form", "ambient", {"process_ambient"}, 4, 4, 72, 14, 16,
         "seed:32:0.2:P,generation1:48:0.4:PAL,generation2:48:0.4:PAL,generation3:48:0.4:PAL,generation4:48:0.4:PAL,fade:32:0.2:P",
         "Four long generations of a process framed by seed and fade sections.", "S054"},
        {"ambient_piano_form", "Ambient piano form", "ambient", {"sparse_piano_form"}, 4, 4, 64, 3.5, 5,
         "a1:16:0.3:K,b:16:0.4:KP,a2:16:0.35:KP,coda:16:0.2:K",
         "Sparse ABA piano piece with a long fading coda.", "general practice convention"},
        {"ambient_dark", "Dark ambient form", "ambient", {"dark_drone_form"}, 4, 4, 54, 11, 13,
         "abyss:32:0.2:P,rumble:48:0.35:PB,apparition:32:0.5:PBL,rumble2:32:0.4:PB,recede:16:0.15:P",
         "Low-register drones with a single melodic apparition.", "general practice convention"},
        {"ambient_meditation", "Meditation", "ambient", {"meditation_twenty"}, 4, 4, 40, 19, 20,
         "breath_in:32:0.15:P,centre:64:0.2:PL,breath_out:32:0.15:P,stillness:32:0.1:P,return:32:0.15:PL",
         "Very slow twenty-minute piece in breath-like long sections.", "general practice convention"},
        {"ambient_soundscape", "Soundscape form", "ambient", {"landscape_form"}, 4, 4, 70, 6, 7.5,
         "dawn:24:0.2:P,motion:32:0.4:PAX,clearing:24:0.5:PAL,motion2:24:0.4:PAX,dusk:8:0.2:P",
         "Textural scene changes with sparse percussion and arpeggios.", "general practice convention"},
        {"ambient_triple", "Ambient waltz drift", "ambient", {"ambient_three_four"}, 3, 4, 60, 6, 7,
         "emerge:24:0.2:P,drift1:48:0.35:PK,bloom:24:0.5:PKL,drift2:24:0.3:PK,dissolve:12:0.15:P",
         "Slow triple-metre ambient piece.", "general practice convention"},
        {"ambient_compound_long", "Compound ambient", "ambient", {"ambient_six_eight_long"}, 6, 8, 48, 15, 17,
         "emerge:32:0.15:P,drift1:64:0.3:PS,swell:48:0.5:PSL,drift2:64:0.3:PS,dissolve:32:0.15:P",
         "Long compound-metre drift with one swell.", "general practice convention"},
        {"folk_jig_set", "Jig set", "folk", {"jig_aabb_set"}, 6, 8, 116, 2.5, 3.5,
         "tune1_a1:8:0.6:LGB,tune1_a2:8:0.6:LGB,tune1_b1:8:0.65:LGB,tune1_b2:8:0.65:LGB,tune1_a3:8:0.65:LGB,tune1_a4:8:0.65:LGB,tune1_b3:8:0.7:LGB,tune1_b4:8:0.7:LGB,tune2_a1:8:0.75:LGBX,tune2_a2:8:0.75:LGBX,tune2_b1:8:0.8:LGBX,tune2_b2:8:0.8:LGBX,tune2_a3:8:0.85:LGBX,tune2_a4:8:0.85:LGBX,tune2_b3:8:0.9:LGBX,tune2_b4:8:0.9:LGBX",
         "Two AABB dance tunes each played twice, the second with percussion.", "general practice convention"},
        {"folk_slip_jig", "Slip jig tune", "folk", {"nine_eight_tune"}, 9, 8, 112, 3.5, 4.5,
         "a1:8:0.6:LGB,a2:8:0.6:LGB,b1:8:0.65:LGB,b2:8:0.65:LGB,a3:8:0.7:LGB,a4:8:0.7:LGB,b3:8:0.75:LGB,b4:8:0.75:LGB,a5:8:0.8:LGBX,a6:8:0.8:LGBX,b5:8:0.8:LGBX,b6:8:0.8:LGBX",
         "AABB tune in 9/8 played three times.", "general practice convention"},
        {"folk_reel", "Reel set", "folk", {"reel_aabb"}, 4, 4, 112, 2.5, 3.5,
         "a1:8:0.65:LGB,a2:8:0.65:LGB,b1:8:0.7:LGB,b2:8:0.7:LGB,a3:8:0.75:LGBX,a4:8:0.75:LGBX,b3:8:0.8:LGBX,b4:8:0.8:LGBX,a5:8:0.85:LGBX,a6:8:0.85:LGBX,b5:8:0.85:LGBX,b6:8:0.85:LGBX",
         "Duple dance tune AABB three times with growing accompaniment.", "general practice convention"},
        {"folk_waltz_tune", "Dance waltz", "folk", {"folk_waltz_aabb"}, 3, 4, 132, 2, 3,
         "a1:16:0.55:LGB,a2:16:0.55:LGB,b1:16:0.6:LGB,b2:16:0.6:LGB,a3:16:0.65:LGB,a4:16:0.65:LGB,b3:16:0.65:LGB,b4:16:0.65:LGB",
         "AABB waltz tune played twice.", "general practice convention"},
        {"folk_bluegrass", "Breakdown with breaks", "folk", {"bluegrass_form"}, 2, 4, 180, 1.5, 2,
         "kickoff:16:0.7:GBL,tune1:32:0.75:GBL,break1:32:0.8:GBL,break2:32:0.85:GBLW,tune2:32:0.8:GBL,tag:8:0.7:GBL",
         "Tune, instrumental breaks by different leads and a tag.", "general practice convention"},
        {"folk_ballad_strophic", "Narrative ballad", "folk", {"story_ballad"}, 4, 4, 84, 5, 6.5,
         "intro:4:0.25:G,stanza1:16:0.45:GL,stanza2:16:0.45:GL,stanza3:16:0.45:GL,stanza4:16:0.45:GL,interlude:8:0.4:GW,stanza5:16:0.5:GLB,stanza6:16:0.5:GLB,outro:4:0.25:G",
         "Long strophic narrative with an instrumental interlude.", "general practice convention"},
        {"folk_call_response_work", "Work-song call and response", "folk", {"call_response_song"}, 4, 4, 100, 2.5, 3.5,
         "call1:4:0.5:LX,response1:4:0.7:LXW,call2:4:0.5:LX,response2:4:0.7:LXW,call3:4:0.5:LX,response3:4:0.7:LXW,call4:4:0.5:LX,response4:4:0.7:LXW,call5:4:0.5:LX,response5:4:0.7:LXW,call6:4:0.5:LX,response6:4:0.7:LXW,call7:4:0.5:LX,response7:4:0.7:LXW,call8:4:0.5:LX,response8:4:0.7:LXW,outro:4:0.4:X",
         "Alternating solo calls and group responses over steady percussion.", "general practice convention"},
        {"folk_polka", "Polka", "folk", {"two_four_dance"}, 2, 4, 120, 2, 3,
         "intro:4:0.6:GB,a1:16:0.65:GBLW,a2:16:0.65:GBLW,b1:16:0.7:GBLW,b2:16:0.7:GBLW,trio:32:0.55:GBL,a3:16:0.75:GBLW,a4:16:0.75:GBLW",
         "Duple dance with strains, a trio and a return.", "general practice convention"},
        {"exp_additive_seven", "Additive 7/8", "experimental", {"seven_eight_form"}, 7, 8, 140, 3, 4,
         "intro:8:0.5:DG,a1:32:0.65:DGBL,b:32:0.75:DGBLA,a2:32:0.7:DGBL,coda:16:0.6:DGB",
         "Riff-based form in 2+2+3 grouping.", "S021"},
        {"exp_progressive_five", "Quintuple progressive", "experimental", {"five_four_prog"}, 5, 4, 120, 4, 5,
         "intro:8:0.5:DGB,theme:16:0.65:DGBL,development:24:0.75:DGBLK,interlude:16:0.4:KP,theme2:16:0.7:DGBL,climax:16:0.9:DGBLKS,coda:8:0.5:GK",
         "Multi-section instrumental in 5/4 with a quiet interlude and climax.", "S021"},
        {"exp_eleven_eight", "11/8 cycle", "experimental", {"eleven_eight_form"}, 11, 8, 160, 3, 4.5,
         "intro:8:0.5:DX,cycle1:32:0.65:DXBL,cycle2:32:0.75:DXBLA,break:8:0.4:X,cycle3:32:0.85:DXBLA,end:8:0.6:DX",
         "Cyclic form in 11/8 (3+3+3+2).", "S021"},
        {"exp_thirteen_eight", "13/8 cycle", "experimental", {"thirteen_eight_form"}, 13, 8, 160, 3, 4.5,
         "intro:8:0.5:DB,a:24:0.65:DBGL,b:24:0.75:DBGLA,a2:24:0.7:DBGL,coda:8:0.55:DB",
         "ABA form in 13/8 (3+3+3+2+2).", "S021"},
        {"exp_seven_four", "7/4 groove", "experimental", {"seven_four_form"}, 7, 4, 132, 4, 5.5,
         "intro:8:0.45:DB,groove1:24:0.6:DBK,theme:16:0.7:DBKL,groove2:24:0.65:DBK,theme2:16:0.75:DBKL,outro:8:0.4:DB",
         "Long-bar 7/4 groove alternating with theme sections.", "S021"},
        {"exp_process_long", "Gradual process", "experimental", {"phase_process_long"}, 4, 4, 144, 18, 20,
         "phase1:96:0.5:KA,phase2:96:0.5:KA,phase3:96:0.5:KA,phase4:96:0.5:KA,phase5:96:0.5:KA,phase6:96:0.5:KA,phase7:96:0.5:KA,resolve:16:0.3:K",
         "Seven long phases of an audible gradual process at constant texture.", "S059"},
        {"exp_stochastic", "Stochastic sections", "experimental", {"cloud_form"}, 4, 4, 90, 7.5, 9,
         "sparse:48:0.25:LX,dense:32:0.85:LXS,sparse2:48:0.3:LX,mixed:32:0.6:LXS,silence_like:16:0.1:X",
         "Contrasting densities of probabilistic events.", "S052"},
        {"exp_serial", "Serial form", "experimental", {"row_form"}, 4, 4, 84, 4, 5.5,
         "prime:16:0.5:LS,inversion:16:0.55:LS,retrograde:16:0.6:LSK,retrograde_inversion:16:0.65:LSK,combination:16:0.75:LSKW,coda:8:0.3:L",
         "Sections presenting the row in its four forms, then combined.", "general practice convention"},
        {"exp_fractal_growth", "Fractal growth", "experimental", {"self_similar_form"}, 4, 4, 100, 7, 9,
         "axiom:8:0.2:L,gen1:16:0.35:LA,gen2:32:0.5:LAB,gen3:64:0.75:LABP,gen4:64:0.9:LABPS,decay:24:0.3:L",
         "Section lengths double as an L-system grows, then decay.", "S053"},
        {"exp_arch_palindrome", "Arch form", "experimental", {"palindrome_form"}, 4, 4, 108, 4, 5.5,
         "a:16:0.3:KP,b:16:0.5:KPL,c:24:0.7:KPLS,d:16:0.95:DKPLSB,c2:24:0.7:KPLS,b2:16:0.5:KPL,a2:16:0.3:KP",
         "Symmetric ABCDCBA arch with the energy peak at the centre.", "general practice convention"},
    };
    return r;
}
// clang-format on

bool validName(const std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; });
}

std::string sectionType(const std::string& label) {
    std::string t = label;
    while (!t.empty() && std::isdigit(static_cast<unsigned char>(t.back()))) t.pop_back();
    return t.empty() ? label : t;
}

Result<TrackRole> roleForLetter(char c) {
    switch (c) {
        case 'D': return TrackRole::Drums;
        case 'B': return TrackRole::Bass;
        case 'K': return TrackRole::Piano;
        case 'C': return TrackRole::Chords;
        case 'P': return TrackRole::Pad;
        case 'S': return TrackRole::Strings;
        case 'A': return TrackRole::Arpeggio;
        case 'G': return TrackRole::Guitar;
        case 'L': return TrackRole::Lead;
        case 'W': return TrackRole::Winds;
        case 'R': return TrackRole::Brass;
        case 'X': return TrackRole::Percussion;
        default: return Result<TrackRole>::fail("gen.bad_template", std::string("unknown role letter '") + c + "'");
    }
}

// Nominal tempo of the MG-060 preset that uses each historical form (for duration reporting only).
double historicalTempo(const std::string& form) {
    static const std::map<std::string, double> t = {{"progressive_trance", 128}, {"pop", 100},        {"edm_short", 130},
                                                    {"classical_aba", 96},       {"ambient_arc", 70}, {"jazz_aaba", 140},
                                                    {"rock", 120},               {"cinematic", 84}};
    auto it = t.find(form);
    return it == t.end() ? 120.0 : it->second;
}

Status checkTemplate(const ArrangementTemplate& t) {
    auto bad = [&](const std::string& why) { return Status::fail("gen.bad_template", "template '" + t.id + "': " + why); };
    if (!validName(t.id)) return bad("id must match [a-z0-9_]+");
    if (t.name.empty() || t.family.empty() || t.description.empty() || t.sources.empty()) return bad("name, family, description and sources are required");
    if (t.meterNumerator < 2 || t.meterNumerator > 15 || (t.meterDenominator != 4 && t.meterDenominator != 8)) return bad("metre must be 2..15 over 4 or 8");
    if (!(t.tempo >= 40 && t.tempo <= 200)) return bad("tempo must be 40..200 BPM");
    if (t.sections.empty() || t.sections.size() > 64) return bad("1..64 sections required");
    int total = 0;
    std::set<std::string> labels;
    for (const auto& s : t.sections) {
        if (!validName(s.label) || !labels.insert(s.label).second) return bad("section labels must be unique [a-z0-9_]+");
        if (s.bars < 1 || s.bars > 2048) return bad("section bars must be 1..2048");
        if (!(s.energy >= 0 && s.energy <= 1)) return bad("section energy must be 0..1");
        if (!t.historical && s.roles.empty()) return bad("every section needs at least one role");
        total += s.bars;
    }
    if (total > 2048) return bad("total bars exceed 2048");
    if (!t.historical) {
        if (t.aliases.empty()) return bad("at least one alias required");
        if (!(t.minMinutes >= 1 && t.minMinutes <= t.maxMinutes && t.maxMinutes <= 20)) return bad("declared window must satisfy 1 <= min <= max <= 20");
        double m = templateMinutes(t, t.tempo);
        if (m < t.minMinutes - 1e-9 || m > t.maxMinutes + 1e-9) {
            std::ostringstream os;
            os << "nominal duration " << m << " min outside the declared window " << t.minMinutes << ".." << t.maxMinutes;
            return bad(os.str());
        }
    }
    return okStatus();
}

struct Catalog {
    std::vector<ArrangementTemplate> all;
    Status status = okStatus();
};

const Catalog& catalog() {
    static const Catalog c = [] {
        Catalog out;
        for (const auto& name : formTemplates()) {
            ArrangementTemplate t;
            t.id = name;
            t.name = name;
            t.family = "historical";
            t.tempo = historicalTempo(name);
            t.description = "MG-060 form template (unchanged).";
            t.sources = "historical";
            t.historical = true;
            auto f = formTemplate(name);
            if (f)
                for (const auto& s : f.value()) t.sections.push_back({s.label, s.type, s.bars, s.energy, {}});
            out.all.push_back(std::move(t));
        }
        for (const auto& r : rows()) {
            ArrangementTemplate t;
            t.id = r.id;
            t.name = r.name;
            t.family = r.family;
            t.aliases = r.aliases;
            t.meterNumerator = r.num;
            t.meterDenominator = r.den;
            t.tempo = r.tempo;
            t.minMinutes = r.lo;
            t.maxMinutes = r.hi;
            t.description = r.description;
            t.sources = r.sources;
            auto s = parseTemplateSections(r.sections);
            if (!s) {
                if (out.status) out.status = Status::fail("gen.bad_template", "template '" + t.id + "': " + s.error().message);
            } else {
                t.sections = s.value();
            }
            out.all.push_back(std::move(t));
        }
        std::set<std::string> names;
        for (const auto& t : out.all) {
            if (!out.status) break;
            if (auto st = checkTemplate(t); !st) { out.status = st; break; }
            if (!names.insert(t.id).second) { out.status = Status::fail("gen.bad_template", "duplicate name '" + t.id + "'"); break; }
            for (const auto& a : t.aliases)
                if (!validName(a) || !names.insert(a).second) { out.status = Status::fail("gen.bad_template", "invalid or duplicate alias '" + a + "'"); break; }
        }
        return out;
    }();
    return c;
}

int editDistance(const std::vector<std::string>& a, const std::vector<std::string>& b) {
    std::vector<int> d(b.size() + 1);
    for (std::size_t j = 0; j <= b.size(); ++j) d[j] = static_cast<int>(j);
    for (std::size_t i = 1; i <= a.size(); ++i) {
        int prevDiag = d[0];
        d[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= b.size(); ++j) {
            int up = d[j];
            d[j] = std::min({d[j] + 1, d[j - 1] + 1, prevDiag + (a[i - 1] != b[j - 1] ? 1 : 0)});
            prevDiag = up;
        }
    }
    return d[b.size()];
}

std::vector<double> energyCurve(const ArrangementTemplate& t, int n) {
    int total = 0;
    for (const auto& s : t.sections) total += s.bars;
    std::vector<double> out;
    for (int k = 0; k < n; ++k) {
        double pos = (k + 0.5) / n * total, acc = 0;
        double e = t.sections.back().energy;
        for (const auto& s : t.sections) {
            if (pos < acc + s.bars) { e = s.energy; break; }
            acc += s.bars;
        }
        out.push_back(e);
    }
    return out;
}

}  // namespace

const std::vector<ArrangementTemplate>& arrangementTemplates() { return catalog().all; }

Status validateArrangementCatalog() { return catalog().status; }

Status validateArrangementTemplate(const ArrangementTemplate& t) { return checkTemplate(t); }

Result<ArrangementTemplate> findArrangementTemplate(const std::string& nameOrAlias) {
    for (const auto& t : arrangementTemplates()) {
        if (t.id == nameOrAlias) return t;
        if (std::find(t.aliases.begin(), t.aliases.end(), nameOrAlias) != t.aliases.end()) return t;
    }
    return Result<ArrangementTemplate>::fail("gen.unknown_form", "unknown form template '" + nameOrAlias + "'");
}

Result<std::vector<TemplateSection>> parseTemplateSections(const std::string& spec) {
    using R = Result<std::vector<TemplateSection>>;
    std::vector<TemplateSection> out;
    std::set<std::string> labels;
    if (!spec.empty() && spec.back() == ',') return R::fail("gen.bad_template", "trailing comma (empty section)");
    std::stringstream ss(spec);
    std::string item;
    while (std::getline(ss, item, ',')) {
        std::vector<std::string> f;
        std::stringstream is(item);
        std::string part;
        while (std::getline(is, part, ':')) f.push_back(part);
        if (f.size() != 4) return R::fail("gen.bad_template", "section '" + item + "' must be label:bars:energy:ROLES");
        TemplateSection s;
        s.label = f[0];
        if (!validName(s.label)) return R::fail("gen.bad_template", "section label '" + s.label + "' must match [a-z0-9_]+");
        if (!labels.insert(s.label).second) return R::fail("gen.bad_template", "duplicate section label '" + s.label + "'");
        s.type = sectionType(s.label);
        char* end = nullptr;
        long bars = std::strtol(f[1].c_str(), &end, 10);
        if (f[1].empty() || *end != '\0' || bars < 1 || bars > 2048) return R::fail("gen.bad_template", "section '" + item + "' needs 1..2048 bars");
        s.bars = static_cast<int>(bars);
        double e = std::strtod(f[2].c_str(), &end);
        if (f[2].empty() || *end != '\0' || !(e >= 0 && e <= 1)) return R::fail("gen.bad_template", "section '" + item + "' needs energy 0..1");
        s.energy = e;
        if (f[3].empty()) return R::fail("gen.bad_template", "section '" + item + "' needs at least one role");
        for (char c : f[3]) {
            auto r = roleForLetter(c);
            if (!r) return R::fail("gen.bad_template", "section '" + item + "': " + r.error().message);
            if (std::find(s.roles.begin(), s.roles.end(), r.value()) == s.roles.end()) s.roles.push_back(r.value());
        }
        out.push_back(std::move(s));
    }
    if (out.empty()) return R::fail("gen.bad_template", "empty template specification");
    return out;
}

std::vector<FormSection> templateFormSections(const ArrangementTemplate& t) {
    std::vector<FormSection> out;
    for (const auto& s : t.sections) out.push_back({s.label, s.type, s.bars, s.energy});
    return out;
}

double templateBeats(const ArrangementTemplate& t) {
    int total = 0;
    for (const auto& s : t.sections) total += s.bars;
    return static_cast<double>(total) * t.meterNumerator * 4.0 / t.meterDenominator;
}

double templateMinutes(const ArrangementTemplate& t, double tempo) { return tempo > 0 ? templateBeats(t) / tempo : 0.0; }

double templateDistance(const ArrangementTemplate& a, const ArrangementTemplate& b) {
    std::vector<std::string> ta, tb;
    for (const auto& s : a.sections) ta.push_back(s.type);
    for (const auto& s : b.sections) tb.push_back(s.type);
    double c1 = static_cast<double>(editDistance(ta, tb)) / static_cast<double>(std::max(ta.size(), tb.size()));
    double c2 = std::min(1.0, std::abs(pmath::log2(templateBeats(a) / templateBeats(b))));
    double c3 = (a.meterNumerator == b.meterNumerator && a.meterDenominator == b.meterDenominator) ? 0.0 : 1.0;
    auto ca = energyCurve(a, 64), cb = energyCurve(b, 64);
    double sum = 0;
    for (std::size_t i = 0; i < ca.size(); ++i) sum += std::abs(ca[i] - cb[i]);
    double c4 = std::min(1.0, 2.0 * sum / static_cast<double>(ca.size()));
    return (c1 + c2 + c3 + c4) / 4.0;
}

bool templateSectionHasRole(const TemplateSection& s, TrackRole r) {
    return s.roles.empty() || std::find(s.roles.begin(), s.roles.end(), r) != s.roles.end();
}

}  // namespace mg::gen
