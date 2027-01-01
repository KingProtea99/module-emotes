// Registers emotes for module composition (docs/index.md "Designer surface")
#include "emotes/sim/EmoteSystem.h"

#include "mealkit/core/Hash.h"
#include "mealkit/core/SystemRegistry.h"
#include "mealkit/core/TextFormat.h"

namespace emotes {

using mealkit::f32;
using mealkit::systems::Components;
using mealkit::systems::Context;
using mealkit::systems::FileNames;
using mealkit::systems::kNoObject;
using mealkit::systems::SourceFile;

namespace {

inline constexpr mealkit::text::Format kFormat{"emote", 1};

enum Event : u32 { kPlayed, kEnded, kUnlocked, kRefused };
enum Action : u32 { kPlay, kStop, kUnlock };

// Seconds with up to 3 decimals, as ticks
bool seconds(const std::string& text, u32& out) {
    u64 milli = 0, scale = 1000;
    bool dot = false;
    if (text.empty() || text == ".") return false;
    for (const char c : text) {
        if (c == '.' && !dot) {
            dot = true;
            continue;
        }
        if (c < '0' || c > '9') return false;
        if (!dot) milli = milli * 10 + static_cast<u64>(c - '0') * 1000;
        else milli += static_cast<u64>(c - '0') * (scale /= 10);
        if (milli > 3600000) return false;
    }
    out = static_cast<u32>((milli * mealkit::reflect::tickRate() + 999) / 1000);
    return true;
}

} // namespace

bool read(Files& out, const std::vector<SourceFile>& files, FileNames& names, std::vector<std::string>& errors) {
    const size_t before = errors.size();
    out = {};
    for (const SourceFile& f : files) {
        std::vector<mealkit::text::Block> blocks;
        mealkit::text::readBlocks(f.text, kFormat, f.asset, "emote", blocks, errors);
        for (const mealkit::text::Block& b : blocks) {
            const std::string where = f.asset + "(" + std::to_string(b.line) + "): ";
            if (out.find(b.name) != kNone) {
                errors.push_back(where + "another file has an emote '" + b.name + "' too");
                continue;
            }
            if (out.book.emotes >= kMaxEmotes) {
                errors.push_back(where + "more than " + std::to_string(kMaxEmotes) + " emotes");
                continue;
            }
            Emote emote;
            emote.key = mealkit::fnv1a(b.name.c_str());
            std::string title = b.name, sticker;
            for (const auto& [key, value] : b.fields) {
                if (key == "title") title = value;
                else if (key == "sticker") sticker = value;
                else if (key == "locked" && (value == "yes" || value == "no")) emote.locked = value == "yes";
                else if ((key == "seconds" && seconds(value, emote.ticks)) || (key == "cooldown" && seconds(value, emote.cooldown))) continue;
                else errors.push_back(where + "can't read '" + key + " " + value + "'");
            }
            out.book.emote[out.book.emotes++] = emote;
            out.names.push_back(b.name);
            out.titles.push_back(title);
            out.stickers.push_back(sticker);
        }
    }
    if (errors.size() != before) out = {};
    mealkit::Hasher h;
    for (const std::string& n : out.names) h.bytes(n.data(), n.size() + 1);
    out.numbering = static_cast<u32>(h.value ^ (h.value >> 32));
    names.with = out.names;
    names.events = out.names;
    return errors.size() == before;
}

namespace {

void attach(Context& c, Emotes& e, u32) {
    e = {};
    e.files = c.dataAs<Files>().numbering;
}

// Offers added, removed or renamed while the match runs (solo play) renumber them
void follow(Context& c, Emotes& e, u32 slot) {
    if (e.files != c.dataAs<Files>().numbering) attach(c, e, slot);
}

void stepAll(Context& c, Components<Emotes> all) {
    const Files& files = c.dataAs<Files>();
    all.forEach([&](Emotes& e, u32 slot) {
        follow(c, e, slot);
        const u32 ended = step(e.emoter);
        if (ended < files.names.size()) c.emit(kEnded, slot, kNoObject, 1.0f, files.names[ended].c_str());
    });
}

// Context::name: the emote (play, unlock)
bool act(Context& c, Emotes& e, u32 slot, u32 action, f32) {
    const Files& files = c.dataAs<Files>();
    follow(c, e, slot);
    if (action == kStop) return stop(e.emoter);
    const u32 i = c.name ? files.find(c.name) : kNone;
    if (i == kNone) return false;
    const auto tell = [&](u32 event) { c.emit(event, slot, kNoObject, 1.0f, files.names[i].c_str()); };
    if (action == kPlay) {
        const Result r = play(e.emoter, files.book, i);
        tell(r == Result::Ok ? kPlayed : kRefused);
        return r == Result::Ok;
    }
    if (!unlock(e.emoter, files.book, i)) return false;
    tell(kUnlocked);
    return true;
}

} // namespace

MEALKIT_SYSTEM(emotes, "emotes") {
    system.component<Emotes>();
    system.files<Files, &read>("emote", ".emote");
    system.events = {"played", "ended", "unlocked", "refused"};
    system.actions = {"play", "stop", "unlock"};
    system.named = {"play", "unlock"};
    system.onInit<Emotes, &attach>();
    system.onStep<Emotes, &stepAll>();
    system.onAct<Emotes, &act>();
}

} // namespace emotes
