/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Trophy speech: the Trophy Gallery and Trophy Collection's openings with the
 * count owned, and in the Gallery the trophy in front, in the figure view and
 * in the trophy list. The game's own text, from the Gallery's string tables
 * (SdToy and SdToyExp), which only the Gallery loads. */
#pragma once
#include "game_text.hpp"
#include "speech.hpp"
#include <cstdint>
#include <string>
#include <string_view>

namespace a11y {

/* A trophy's strings, as the Gallery's info panel shows them: its name, the
 * game's text about it, the game it first appeared in and that game's
 * system and date line. */
enum class TrophyString { name = 0, text = 1, game = 2, year = 3 };

/* A trophy's string by trophy number, or nullptr while the table is not
 * loaded. */
using TrophyStrings = const std::uint8_t* (*)(TrophyString kind, int trophy);

/* One Gallery frame as the game has it. */
struct TrophyView {
    bool list_open = false; /* the trophy list (B from the info panel) is up */
    int trophy = -1;        /* the trophy in front or highlighted, or -1 */
};

class TrophySpeech {
public:
    /* speech must outlive this. */
    TrophySpeech(Speech& speech, GameTextSource text, TrophyStrings strings)
        : m_speech(speech), m_text(text), m_strings(strings) {}

    /* The Gallery or the Collection has loaded: its name (the scene table's
     * line) and how many trophies the player owns. Interrupts. */
    void entered(std::string_view screen, int owned);

    /* Once a Gallery frame, after the frame's input: a new trophy in front
     * is named, with its text, in the figure view; the list says its rows by
     * name only. */
    void gallery_frame(const TrophyView& view);

private:
    std::string game_words(TrophyString kind, int trophy);
    std::string trophy_words(int trophy, bool list);

    Speech& m_speech;
    GameTextSource m_text;
    TrophyStrings m_strings;
    bool m_list_open = false;
    int m_trophy = -1;
    int m_wait = 0;            /* frames left before the view is read again */
    bool m_queue_next = false; /* the next line waits for the opening */
    LogOnce m_log_once;
};

}  // namespace a11y
