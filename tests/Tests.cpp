// Emotes module tests: rules, loading and its problems, the registered system, the screen's values, the example.
#include "emotes/sim/EmoteSystem.h"
#include "emotes/view/EmotesView.h"

#include "mealkit/core/Composition.h"
#include "mealkit/core/Hash.h"
#include "mealkit/platform/Paths.h"

#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <type_traits>

static int g_failed = 0;
#define CHECK(x)                                                                                                       \
    do {                                                                                                               \
        if (!(x)) {                                                                                                    \
            std::printf("%s(%d): FAIL %s\n", __FILE__, __LINE__, #x);                                                  \
            ++g_failed;                                                                                                \
        }                                                                                                              \
    } while (0)

using namespace emotes;
namespace sys = mealkit::systems;

static_assert(std::is_trivially_copyable_v<Emoter> && !mealkit::reflect::hasStringField<Emoter>());

struct NoStrings {
    bool has(const std::string&) const { return false; }
    std::string get(const std::string&) const { return {}; }
};

static void rules() {
    Book book;
    book.emotes = 3;
    book.emote[0] = {1, 3, 5, false};
    book.emote[1] = {2, 0, 0, false};
    book.emote[2] = {3, 2, 0, true};
    Emoter e;
    CHECK(play(e, book, 2) == Result::Locked && play(e, book, 9) == Result::Unknown && play(e, book, 0) == Result::Ok && e.playing == 1);
    CHECK(play(e, book, 1) == Result::Waiting);
    CHECK(step(e) == kNone && step(e) == kNone && step(e) == 0 && !e.playing && e.wait == 2);
    step(e);
    step(e);
    CHECK(play(e, book, 1) == Result::Ok);
    for (int i = 0; i < 100; ++i) CHECK(step(e) == kNone);
    CHECK(e.playing == 2 && stop(e) && !stop(e));
    CHECK(unlock(e, book, 2) && !unlock(e, book, 2) && !unlock(e, book, 0) && play(e, book, 2) == Result::Ok);
}

static std::string slurp(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

static void loading() {
    Files files;
    sys::FileNames names;
    std::vector<std::string> errors;
    const char* bad = "@format emote 1\nemote a\n  seconds x\nemote b\n  locked maybe\n";
    CHECK(!read(files, {{"emote/bad.emote", bad}}, names, errors) && files.book.emotes == 0 && errors.size() == 2);
    errors.clear();
    CHECK(read(files, {{"emote/x.emote", slurp(std::string(EMOTES_MODULE_DIR) + "/docs/examples/friends.emote")}}, names, errors));
    CHECK(files.book.emotes == 4 && files.find("sit") == 2 && files.book.emote[2].ticks == 0 && files.book.emote[3].locked);
    CHECK(files.book.emote[1].ticks == (2500 * mealkit::reflect::tickRate() + 999) / 1000);
    Emoter e;
    WheelVm wheel;
    BubbleVm bubble;
    fill(wheel, e, files, NoStrings{});
    CHECK(wheel.rowsCount == 4 && wheel.rows[3].locked && wheel.rows[3].blocked && !wheel.rows[0].blocked);
    fill(bubble, e, files, NoStrings{});
    CHECK(!bubble.shown);
    play(e, files.book, 2);
    fill(bubble, e, files, NoStrings{});
    CHECK(bubble.shown && bubble.text == "Sit down");
}

static void composed() {
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "mealkit_emotes_tests";
    fs::remove_all(dir);
    fs::create_directories(dir / "assets/emote");
    std::ofstream(dir / "assets/emote/a.emote", std::ios::binary) << "@format emote 1\nemote wave\n  seconds 1\nemote win\n  locked yes\n";
    const std::string before = mealkit::projectRoot();
    mealkit::setProjectRoot(dir.string());
    sys::Composition composition;
    std::vector<std::string> errors;
    CHECK(sys::parseComposition("@format compose 1\nkind Match\n  use emotes\norder\n  emotes\n", "game.compose", composition, errors));
    sys::Runner runner;
    sys::ComponentStore parts;
    CHECK(runner.setup(composition, {}, parts, errors));
    for (const std::string& e : errors) std::printf("%s\n", e.c_str());
    const auto act = [&](const char* action, const char* with) { return runner.actMatch(parts, "emotes", action, 1.0f, 1, with); };
    runner.clearEvents();
    CHECK(!act("play", "win") && act("unlock", "win") && act("play", "wave") && !act("play", "nothing") && act("stop", nullptr));
    const Emotes* e = emotesOf(parts);
    CHECK(e && !e->emoter.playing && runner.events().size() == 3);
    mealkit::setProjectRoot(before);
    fs::remove_all(dir);
}

int main() {
    rules();
    loading();
    composed();
    if (g_failed) {
        std::printf("%d check(s) failed\n", g_failed);
        return 1;
    }
    std::printf("emotes tests passed\n");
    return 0;
}
