// Two players waving and cheering at each other.
#include "emotes/sim/Emotes.h"

#include "mealkit/editor/ModuleDemo.h"

namespace {

using mealkit::u32;
using namespace emotes;

constexpr const char* kTitles[] = {"Wave", "Cheer", "Sit down", "Sparkle pose"};
constexpr const char* kStickers[] = {"Hi!", "Yay!", "zzz", "* sparkle *"};

Book demoBook() {
    const u32 rate = mealkit::reflect::tickRate();
    Book book;
    book.emotes = 4;
    book.emote[0] = {1, rate * 2, rate, false};
    book.emote[1] = {2, rate * 2, rate * 2, false};
    book.emote[2] = {3, 0, 0, false};
    book.emote[3] = {4, rate * 3, rate * 3, true};
    return book;
}

} // namespace

MEALKIT_MODULE_DEMO(emotes_demo, "emotes", "Wave, cheer and unlock a pose") {
    static mealkit::editor::ModuleDemo demo = mealkit::editor::ModuleDemo::atGameRate();
    static Book book;
    static Emoter mine, friendly;

    const u32 steps = demo.begin(window, "Gestures and stickers everyone sees. The list is text files; who shows what is game state.");
    if (demo.restarted()) {
        book = demoBook();
        mine = {};
        friendly = {};
    }
    for (u32 i = 0; i < steps; ++i) {
        const u32 tick = demo.nextTick();
        const u32 ended = step(mine);
        if (ended != kNone) demo.event("ended: %s", kTitles[ended]);
        step(friendly);
        if (tick % (mealkit::reflect::tickRate() * 4) == mealkit::reflect::tickRate()) play(friendly, book, (tick / mealkit::reflect::tickRate()) % 2);
    }

    demo.beginMain();
    demo.section("Two players");
    const auto c = demo.canvas("##stage", 0.0f, ImGui::GetFontSize() * 14.0f);
    const float w = c.size.x, h = c.size.y;
    const auto player = [&](float x, const Emoter& e, ImU32 color, const char* name) {
        const bool sitting = e.playing == 3;
        const float ground = h * 0.86f, top = ground - (sitting ? 46.0f : 78.0f);
        c.draw->AddRectFilled(c(x - 18, top + 30), c(x + 18, ground), color, 10.0f);
        c.draw->AddCircleFilled(c(x, top + 12), 20.0f, IM_COL32(245, 214, 190, 255));
        c.draw->AddCircleFilled(c(x - 6, top + 11), 2.5f, IM_COL32(40, 30, 40, 255));
        c.draw->AddCircleFilled(c(x + 6, top + 11), 2.5f, IM_COL32(40, 30, 40, 255));
        c.draw->AddText(c(x - ImGui::CalcTextSize(name).x * 0.5f, ground + 4), ImGui::GetColorU32(ImGuiCol_TextDisabled), name);
        if (!e.playing) return;
        const char* text = kStickers[e.playing - 1];
        const float half = ImGui::CalcTextSize(text).x * 0.5f + 14.0f;
        c.draw->AddRectFilled(c(x - half, top - 46), c(x + half, top - 14), IM_COL32(255, 255, 255, 240), 14.0f);
        c.draw->AddText(c(x - half + 14, top - 39), IM_COL32(30, 34, 48, 255), text);
    };
    player(w * 0.3f, mine, IM_COL32(90, 140, 240, 255), "You");
    player(w * 0.7f, friendly, IM_COL32(226, 110, 150, 255), "Friend");
    demo.endCanvas(c);
    demo.endMain();

    demo.beginSide();
    demo.section("Your emotes");
    for (u32 i = 0; i < book.emotes; ++i) {
        ImGui::BeginDisabled(canPlay(mine, book, i) != Result::Ok);
        if (demo.button(kTitles[i], -FLT_MIN) && play(mine, book, i) == Result::Ok) demo.event("you: %s", kTitles[i]);
        ImGui::EndDisabled();
    }
    demo.section("Do something");
    if (demo.button("Walk away", -FLT_MIN) && stop(mine)) demo.event("stopped: you moved");
    if (demo.button("Unlock the pose", -FLT_MIN) && unlock(mine, book, 3)) demo.event("unlocked: %s", kTitles[3]);
    demo.endSide();

    demo.lookFor({{"Wave twice", "The buttons stay dim until the wait is over."}, {"Sit down, then walk away", "An emote without a length lasts until stopped."}});
    demo.events();
    demo.code("emotes::play(slot.emoter, book, command.emote); // from the player's confirmed command\n"
              "emotes::step(slot.emoter);                     // every tick");
}
