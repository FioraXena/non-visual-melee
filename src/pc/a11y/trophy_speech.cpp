/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "trophy_speech.hpp"
#include "sentences.hpp"

namespace a11y {
namespace {

/* The fork's own words. */
constexpr std::string_view kList = "Trophy list.";
constexpr std::string_view kAppearsIn = "Appears in: ";

/* Choosing a row with A closes the list a few frames before the figure view
 * shows the chosen trophy: the view is read again once it has caught up, so
 * the trophy left behind is not said first. */
constexpr int kSettleFrames = 6;

}  // namespace

void TrophySpeech::entered(std::string_view screen, int owned) {
    m_list_open = false;
    m_trophy = -1;
    m_wait = 0;
    std::string text(screen);
    if (owned >= 0) {
        add_sentence(
            text, owned == 1 ? std::string("1 trophy") : std::to_string(owned) + " trophies");
    }
    end_sentence(text);
    m_speech.announce(text, Mode::interrupt);
    m_queue_next = true;
}

void TrophySpeech::gallery_frame(const TrophyView& view) {
    std::string text;
    if (view.list_open != m_list_open) {
        m_list_open = view.list_open;
        m_trophy = -1;
        if (m_list_open) {
            text = kList;
            m_wait = 0;
        } else {
            m_wait = kSettleFrames;
        }
    }
    if (m_wait > 0) {
        m_wait--;
        return;
    }
    if (view.trophy < 0 || view.trophy == m_trophy) {
        if (!text.empty()) {
            m_speech.announce(text, Mode::interrupt);
            m_queue_next = false;
        }
        return;
    }
    m_trophy = view.trophy;
    add_sentence(text, trophy_words(view.trophy, m_list_open));
    end_sentence(text);
    /* The first waits for the opening; a move cuts off the last trophy. */
    m_speech.announce(text, m_queue_next ? Mode::queue : Mode::interrupt);
    m_queue_next = false;
}

std::string TrophySpeech::trophy_words(int trophy, bool list) {
    std::string text = game_words(TrophyString::name, trophy);
    if (text.empty()) {
        text = "Trophy " + std::to_string(trophy + 1);
    }
    if (list) {
        return text;
    }
    add_sentence(text, game_words(TrophyString::text, trophy));
    std::string games = game_words(TrophyString::game, trophy);
    add_part(games, game_words(TrophyString::year, trophy));
    if (!games.empty()) {
        add_sentence(text, std::string(kAppearsIn) + games);
    }
    return text;
}

std::string TrophySpeech::game_words(TrophyString kind, int trophy) {
    const std::uint8_t* bytes = m_strings != nullptr ? m_strings(kind, trophy) : nullptr;
    std::string what = "[a11y] trophy " + std::to_string(trophy) + " string " +
                       std::to_string(static_cast<int>(kind));
    if (bytes == nullptr) {
        m_log_once(what + ": no game text");
        return "";
    }
    return spoken_game_text(bytes, m_text, m_log_once, what);
}

}  // namespace a11y
