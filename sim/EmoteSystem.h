#pragma once

#include "emotes/sim/Emotes.h"

#include "mealkit/core/Composition.h"

#include <string>
#include <string_view>
#include <vector>

// The registered system (sim/EmoteSystem.cpp, docs/index.md "Designer surface"): its emotes are the project's assets/emote/*.emote files
namespace emotes {

// What the files hold. View code reads it with runner.fileData<emotes::Files>("emotes")
struct Files {
    Book book;
    u32 numbering = 0;                 // changes when emotes are numbered differently
    std::vector<std::string> names;
    std::vector<std::string> titles;   // per emote: a strings key or the text
    std::vector<std::string> stickers; // per emote: what the bubble shows (empty: the title)

    u32 find(std::string_view name) const {
        for (u32 i = 0; i < names.size(); ++i)
            if (names[i] == name) return i;
        return kNone;
    }
};

// Reads .emote texts. Also usable without composition.
bool read(Files& out, const std::vector<mealkit::systems::SourceFile>& files, mealkit::systems::FileNames& names, std::vector<std::string>& errors);

// State of the registered system
MEALKIT_STRUCT(Emotes) {
    MEALKIT_FIELD(Emoter, emoter, {}, "Emoter");
    MEALKIT_FIELD(u32, files, 0, "Which emote files the numbers belong to");
};

inline const Emotes* emotesOf(const mealkit::systems::ComponentStore& parts, const char* kind = mealkit::systems::kMatchKind, u32 slot = 0) {
    return parts.find<Emotes>(kind, slot, "emotes");
}

} // namespace emotes
