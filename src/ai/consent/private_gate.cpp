// MG-4338: the rule that keeps songs with private marks away from every AI. Qt-free.
#include "midigenesis/ai/private_gate.h"

namespace mg::ai {

SongContent SongContent::of(const Composition& song, PrivateMarksSource present) {
    return SongContent(Kind::FullSong, privateMarksOf(song), std::move(present));
}

SongContent SongContent::askedIn(PrivateMarksSource present) { return SongContent(Kind::FullSong, {}, std::move(present)); }

SongContent SongContent::ofText(std::string_view text) {
    if (!isPrivateText(text)) return noSong();
    PrivateMark whole;  // which song it came from isn't known any more, so the text is private as a whole
    whole.id = "pm1";
    PrivateMarks marks{PrivateState::Whole, {whole}};
    return SongContent(Kind::FullSong, marks, [marks] { return marks; });
}

PrivateMarks SongContent::marksNow() const {
    if (kind_ == Kind::NoSong) return {};
    if (kind_ == Kind::Unstated || !present_) return PrivateMarks{PrivateState::Unreadable, {}};
    return joinPrivateMarks(own_, present_());
}

std::optional<Error> privateRefusal(const PrivateMarks& marks) {
    switch (marks.state) {
        case PrivateState::None: return std::nullopt;
        case PrivateState::Some:
            return Error{"private.part", "Not sent: parts of this song are marked private, and AI features can't use such a song yet. "
                                         "Remove the marks in \"Private parts\" if an AI may see them."};
        case PrivateState::Whole: return Error{"private.whole_song", "Not sent: this song is private as a whole. Remove the mark in \"Private parts\" if an AI may see it."};
        case PrivateState::Unsettled:
            return Error{"private.unsettled", "Not sent: a private part of this song lost its place, so the whole song counts as private. "
                                              "Open \"Private parts\" to settle it."};
        case PrivateState::Unreadable:
            if (marks.uncheckedCopy)  // owner wording (draft): words-private.md 901
                return Error{"private.unreadable", "Not sent: this song was restored from a copy, and it was not checked whether its original has private "
                                                   "marks, so the whole song counts as private. If an AI may see it, press \"Open to AI\" in \"Private parts\"."};
            if (marks.damagedHistory)  // owner wording (draft): words-private.md 914
                return Error{"private.unreadable", "Not sent: a history record of this song is damaged, so it isn't known whether private marks are missing, "
                                                   "and the whole song counts as private. If an AI may see it, press \"Open to AI\" in \"Private parts\"."};
            break;
    }
    return Error{"private.unreadable", "Not sent: the private marks of this song can't be read, so the whole song counts as private. "
                                       "Open \"Private parts\" to settle it."};
}

std::string privateSendLine(const PrivateMarks& marks) {
    const auto no = privateRefusal(marks);
    return no ? no->message : std::string("No part of this song is marked private.");
}

std::optional<Error> privateRefusal(const SongContent& content) {
    if (content.kind() == SongContent::Kind::NoSong) return std::nullopt;
    if (content.kind() == SongContent::Kind::Unstated)
        return Error{"private.no_statement", "Not sent: this request doesn't say whether it holds a part of a song."};
    return privateRefusal(content.marksNow());
}

std::optional<Error> privateTextRefusal(std::initializer_list<std::string_view> words) {
    for (const auto& w : words)
        if (isPrivateText(w))
            return Error{"private.text", "Not sent: these words hold a text that was written from a song with private parts (the line "
                                         "\"midigenesis-private\"). Take that text out."};
    return std::nullopt;
}

}  // namespace mg::ai
