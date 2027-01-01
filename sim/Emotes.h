#pragma once

#include "mealkit/core/Reflect.h"

// Emotes (docs/index.md): gestures and stickers a player shows to the others. The list is the Book (from the .emote files, not
// state). The state (Emoter) is integers only, so it hashes, snapshots and rolls back like any other field: one per player.
// The game plays the animation or draws the sticker for `playing`.
namespace emotes {

using mealkit::u32;
using mealkit::u64;
using mealkit::u8;

inline constexpr u32 kMaxEmotes = 32;
inline constexpr u32 kNone = 0xFFFFFFFFu;

struct Emote {
    u64 key = 0;      // of the name
    u32 ticks = 0;    // how long it lasts (0: until stopped)
    u32 cooldown = 0; // ticks before this player may play any emote again
    bool locked = false;
};

struct Book {
    Emote emote[kMaxEmotes];
    u32 emotes = 0;
};

MEALKIT_STRUCT(Emoter) {
    MEALKIT_FIELD(u32, playing, 0, "Emote number + 1 (0: none)");
    MEALKIT_FIELD(u32, left, 0, "Ticks left");
    MEALKIT_FIELD(u32, wait, 0, "Ticks until the next one");
    MEALKIT_FIELD(u64, unlocked, 0, "Unlocked, one bit per emote");
};

MEALKIT_ENUM(Result, u8, Ok, Waiting, Locked, Unknown)

inline bool available(const Emoter& e, const Book& book, u32 i) { return i < book.emotes && (!book.emote[i].locked || ((e.unlocked >> i) & 1u)); }

// Whether play() would work, for greying out a button
inline Result canPlay(const Emoter& e, const Book& book, u32 i) {
    if (i >= book.emotes) return Result::Unknown;
    if (!available(e, book, i)) return Result::Locked;
    return e.wait ? Result::Waiting : Result::Ok;
}

// Starts one, replacing what is playing
inline Result play(Emoter& e, const Book& book, u32 i) {
    const Result r = canPlay(e, book, i);
    if (r != Result::Ok) return r;
    e.playing = i + 1;
    e.left = book.emote[i].ticks;
    e.wait = book.emote[i].cooldown;
    return r;
}

// For when the player moves or is hit. The wait stays.
inline bool stop(Emoter& e) {
    if (!e.playing) return false;
    e.playing = 0;
    e.left = 0;
    return true;
}

inline bool unlock(Emoter& e, const Book& book, u32 i) {
    if (i >= book.emotes || available(e, book, i)) return false;
    e.unlocked |= u64{1} << i;
    return true;
}

// Once per tick. Returns the emote that ended by itself (kNone: none).
inline u32 step(Emoter& e) {
    if (e.wait) --e.wait;
    if (!e.playing || !e.left || --e.left) return kNone;
    const u32 ended = e.playing - 1;
    e.playing = 0;
    return ended;
}

} // namespace emotes
