#pragma once

#include "emotes/sim/EmoteSystem.h"

#include <string>

// Emote screen values (assets/ui/emote_wheel.ui and emote_bubble.ui). Fill them every frame; when a row is pressed, ask the
// simulation to play emote `index`.
namespace emotes {

MEALKIT_STRUCT(RowVm) {
    MEALKIT_FIELD(std::string, title, {}, "Emote");
    MEALKIT_FIELD(std::string, sticker, {}, "Its sticker");
    MEALKIT_FIELD(u32, index, 0, "Emote number");
    MEALKIT_FIELD(bool, blocked, false, "Can't be played now (shown dimmed)");
    MEALKIT_FIELD(bool, locked, false, "Not unlocked yet");
};

MEALKIT_VIEWMODEL(WheelVm) {
    MEALKIT_FIELD(bool, open, false, "The list is shown");
    MEALKIT_LIST(RowVm, rows, kMaxEmotes, "Emotes");
};

MEALKIT_VIEWMODEL(BubbleVm) {
    MEALKIT_FIELD(bool, shown, false, "A bubble is shown");
    MEALKIT_FIELD(std::string, text, {}, "Sticker, or the emote's name");
};

// The strings file line of a key when there is one, otherwise the text itself. `strings` has has(key) and get(key).
template <class Strings>
inline std::string textOf(const Strings& strings, const std::string& key) {
    if (strings.has(key)) return std::string(strings.get(key));
    return key;
}

template <class Strings>
inline void fill(WheelVm& vm, const Emoter& emoter, const Files& files, const Strings& strings) {
    vm.rowsCount = 0;
    for (u32 i = 0; i < files.book.emotes; ++i) {
        RowVm& row = vm.rows[vm.rowsCount++];
        row.title = textOf(strings, files.titles[i]);
        row.sticker = textOf(strings, files.stickers[i]);
        row.index = i;
        row.locked = !available(emoter, files.book, i);
        row.blocked = canPlay(emoter, files.book, i) != Result::Ok;
    }
}

template <class Strings>
inline void fill(BubbleVm& vm, const Emoter& emoter, const Files& files, const Strings& strings) {
    vm.shown = emoter.playing && emoter.playing <= files.book.emotes;
    if (!vm.shown) {
        vm.text.clear();
        return;
    }
    const u32 i = emoter.playing - 1;
    vm.text = textOf(strings, files.stickers[i].empty() ? files.titles[i] : files.stickers[i]);
}

} // namespace emotes
