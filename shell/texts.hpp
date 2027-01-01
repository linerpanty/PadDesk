#pragma once
// Our own words in Windows, where it has none itself: a file for each language in texts/. The kernel uses them, too, for the
// menus of files (kernel/src/registry.cpp).

enum class Text {
#define TEXT_(id, text) id,
#include "texts/en.inc"
#undef TEXT_
};

#ifdef PADDESK
#include <array>
#include <string_view>

// Keep the shared translations and registry identifiers intact. Only brand the displayed strings.
template <size_t N>
consteval auto paddesk_text(const char16_t (&text)[N]) {
    std::array<char16_t, N> result{};
    std::u16string_view rest(text);
    size_t pos = 0;
    while (!rest.empty()) {
        if (rest.starts_with(u"PocketNT")) {
            for (char16_t ch : std::u16string_view(u"PadDesk")) result[pos++] = ch;
            rest.remove_prefix(8);
        } else {
            result[pos++] = rest.front();
            rest.remove_prefix(1);
        }
    }
    return result;
}
#define TEXT_(id, text) case Text::id: { static constexpr auto value = paddesk_text(text); return value.data(); }
#else
#define TEXT_(id, text) case Text::id: return text;
#endif
// `lcid` is the number of Windows' language; English where we have no words in it.
inline const char16_t *text_in(unsigned lcid, Text t) {
    if (lcid == 0x404 || lcid == 0xC04 || lcid == 0x1404) switch (t) {
#include "texts/zh-Hant.inc"
    }
    switch (lcid & 0x3FF) {
    case 0x01: switch (t) {
#include "texts/ar.inc"
    } break;
    case 0x05: switch (t) {
#include "texts/cs.inc"
    } break;
    case 0x07: switch (t) {
#include "texts/de.inc"
    } break;
    case 0x0A: switch (t) {
#include "texts/es.inc"
    } break;
    case 0x0C: switch (t) {
#include "texts/fr.inc"
    } break;
    case 0x10: switch (t) {
#include "texts/it.inc"
    } break;
    case 0x11: switch (t) {
#include "texts/ja.inc"
    } break;
    case 0x12: switch (t) {
#include "texts/ko.inc"
    } break;
    case 0x13: switch (t) {
#include "texts/nl.inc"
    } break;
    case 0x15: switch (t) {
#include "texts/pl.inc"
    } break;
    case 0x16: switch (t) {
#include "texts/pt.inc"
    } break;
    case 0x18: switch (t) {
#include "texts/ro.inc"
    } break;
    case 0x19: switch (t) {
#include "texts/ru.inc"
    } break;
    case 0x1E: switch (t) {
#include "texts/th.inc"
    } break;
    case 0x1F: switch (t) {
#include "texts/tr.inc"
    } break;
    case 0x22: switch (t) {
#include "texts/uk.inc"
    } break;
    case 0x04: switch (t) {
#include "texts/zh-Hans.inc"
    } break;
    }
    switch (t) {
#include "texts/en.inc"
    }
    return u"";
}
#undef TEXT_

#ifdef _WIN32
inline const wchar_t *text_of(Text t) { return reinterpret_cast<const wchar_t *>(text_in(GetUserDefaultUILanguage(), t)); }
inline bool right_to_left() { return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_ARABIC; }
#endif
