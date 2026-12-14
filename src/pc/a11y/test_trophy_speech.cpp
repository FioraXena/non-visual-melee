/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Trophy speech against the hooks' calls as the Gallery and Collection make
 * them, over a fake screen reader bridge and hand-written trophy strings
 * (the US disc's text for Mario and Lakitu): the openings with the count, the
 * figure view's full text, the list's names, the list closing, queueing and a
 * trophy whose strings are missing. Links trophy_speech.cpp, game_text.cpp
 * and speech.cpp only, so this file supplies the pc_log_line that main.c
 * normally provides. */
#include "speech.hpp"
#include "trophy_speech.hpp"
#include <cassert>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace {

std::vector<std::string> s_lines;

struct Output {
    std::string text;
    bool interrupt;

    bool operator==(const Output&) const = default;
};

using Outputs = std::vector<Output>;

class FakeBridge final : public a11y::ScreenReaderBridge {
public:
    explicit FakeBridge(Outputs& outputs) : m_outputs(outputs) {}

    std::string init() override { return "Fake"; }
    void shutdown() override {}
    std::string output(std::string_view utf8, bool interrupt) override {
        m_outputs.push_back(Output{std::string(utf8), interrupt});
        return "";
    }

private:
    Outputs& m_outputs;
};

using Bytes = std::vector<std::uint8_t>;

/* PAL game text, one byte a glyph, so ASCII stays itself; '\n' is a line
 * break. */
Bytes game_text(const char* text) {
    Bytes out;
    for (; *text != '\0'; text++) {
        out.push_back(*text == '\n' ? std::uint8_t{0x03} : static_cast<std::uint8_t>(*text));
    }
    out.push_back(0x00);
    return out;
}

constexpr int kMario = 0;
constexpr int kLakitu = 163;
constexpr int kNoText = 5; /* a trophy the table lacks */

using a11y::TrophyString;

const std::map<std::pair<int, int>, Bytes>& table() {
    static const std::map<std::pair<int, int>, Bytes> strings = {
        {{kMario, 0}, game_text("Mario")},
        {{kMario, 1}, game_text("Known worldwide\nas Mr. Nintendo, Mario\nuses his incredible\n"
                                "jumping ability.")},
        {{kMario, 2}, game_text("Donkey Kong")},
        {{kMario, 3}, game_text("Arcade 1981")},
        {{kLakitu, 0}, game_text("Lakitu")},
        {{kLakitu, 1}, game_text("These airborne menaces\nused to ride their\nclouds.")},
        {{kLakitu, 2}, game_text("Super Mario Bros.")},
        {{kLakitu, 3}, game_text("10/85")},
    };
    return strings;
}

const std::uint8_t* strings(TrophyString kind, int trophy) {
    auto it = table().find({trophy, static_cast<int>(kind)});
    return it == table().end() ? nullptr : it->second.data();
}

const std::string kMarioFull = "Mario. Known worldwide as Mr. Nintendo, Mario uses his incredible "
                               "jumping ability. Appears in: Donkey Kong, Arcade 1981.";
const std::string kLakituFull =
    "Lakitu. These airborne menaces used to ride their clouds. Appears in: Super Mario Bros., "
    "10/85.";

struct Fixture {
    Outputs outputs;
    a11y::Speech speech{a11y::Config{true, true}, std::make_unique<FakeBridge>(outputs)};
    a11y::TrophySpeech reader{speech, a11y::GameTextSource{true, nullptr}, strings};

    Fixture() {
        speech.init();
        s_lines.clear();
    }

    Outputs take() {
        Outputs said = std::move(outputs);
        outputs.clear();
        return said;
    }

    /* One Gallery frame; returns what was said. */
    Outputs frame(int trophy, bool list_open = false) {
        reader.gallery_frame(a11y::TrophyView{list_open, trophy});
        return take();
    }

    /* Frames until something is said, at most 30. */
    Outputs until_said(int trophy, bool list_open = false) {
        for (int i = 0; i < 30; i++) {
            Outputs said = frame(trophy, list_open);
            if (!said.empty()) {
                return said;
            }
        }
        return {};
    }
};

void the_gallery_says_its_count_then_the_trophy_in_front_queued() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    Outputs said = f.take();
    assert(said.size() == 1);
    assert(said[0] == (Output{"Trophy gallery. 2 trophies.", true}));
    said = f.frame(kMario);
    assert(said.size() == 1);
    assert(said[0] == (Output{kMarioFull, false}));
    /* Once only. */
    for (int i = 0; i < 30; i++) {
        assert(f.frame(kMario).empty());
    }
}

void one_trophy_is_said_in_the_singular() {
    Fixture f;
    f.reader.entered("Trophy collection.", 1);
    Outputs said = f.take();
    assert(said.size() == 1 && said[0].text == "Trophy collection. 1 trophy.");
}

void an_unknown_count_says_the_screen_alone() {
    Fixture f;
    f.reader.entered("Trophy collection.", -1);
    Outputs said = f.take();
    assert(said.size() == 1 && said[0].text == "Trophy collection.");
}

void a_move_interrupts_with_the_next_trophy() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    f.frame(kMario);
    Outputs said = f.frame(kLakitu);
    assert(said.size() == 1);
    assert(said[0] == (Output{kLakituFull, true}));
}

void the_list_says_its_name_then_names_only() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    f.frame(kLakitu);
    /* B from the info panel: the list opens on the trophy in front. */
    Outputs said = f.frame(kLakitu, true);
    assert(said.size() == 1);
    assert(said[0] == (Output{"Trophy list. Lakitu.", true}));
    said = f.frame(kMario, true);
    assert(said.size() == 1);
    assert(said[0] == (Output{"Mario.", true}));
    assert(f.frame(kMario, true).empty());
}

void choosing_from_the_list_says_the_chosen_trophy_once_the_view_has_caught_up() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    f.frame(kLakitu);
    f.frame(kLakitu, true);
    f.frame(kMario, true);
    /* A: the list closes while the view still shows Lakitu for a few
     * frames. */
    assert(f.frame(kLakitu).empty());
    assert(f.frame(kLakitu).empty());
    Outputs said = f.until_said(kMario);
    assert(said.size() == 1);
    assert(said[0] == (Output{kMarioFull, true}));
}

void the_list_closed_on_the_same_trophy_says_it_again() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    f.frame(kMario);
    f.frame(kMario, true);
    Outputs said = f.until_said(kMario);
    assert(said.size() == 1 && said[0].text == kMarioFull);
}

void a_trophy_without_strings_is_said_by_number_and_logged_once() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    Outputs said = f.frame(kNoText);
    assert(said.size() == 1 && said[0].text == "Trophy 6.");
    f.frame(kMario);
    f.frame(kNoText);
    std::size_t logged = 0;
    for (const std::string& line : s_lines) {
        logged += line.find("trophy 5 string 0: no game text") != std::string::npos;
    }
    assert(logged == 1);
}

void nothing_in_front_says_nothing() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 0);
    f.take();
    for (int i = 0; i < 30; i++) {
        assert(f.frame(-1).empty());
    }
}

void a_new_visit_says_the_trophy_again() {
    Fixture f;
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    f.frame(kMario);
    f.reader.entered("Trophy gallery.", 2);
    f.take();
    Outputs said = f.frame(kMario);
    assert(said.size() == 1 && said[0] == (Output{kMarioFull, false}));
}

}  // namespace

extern "C" void pc_log_line(const char* fmt, ...) {
    char line[512];
    va_list ap;
    va_start(ap, fmt);
    std::vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    s_lines.emplace_back(line);
}

int main() {
    the_gallery_says_its_count_then_the_trophy_in_front_queued();
    one_trophy_is_said_in_the_singular();
    an_unknown_count_says_the_screen_alone();
    a_move_interrupts_with_the_next_trophy();
    the_list_says_its_name_then_names_only();
    choosing_from_the_list_says_the_chosen_trophy_once_the_view_has_caught_up();
    the_list_closed_on_the_same_trophy_says_it_again();
    a_trophy_without_strings_is_said_by_number_and_logged_once();
    nothing_in_front_says_nothing();
    a_new_visit_says_the_trophy_again();
    std::cout << "trophy_speech: all tests passed\n";
    return 0;
}
