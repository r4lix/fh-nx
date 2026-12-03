// Host-side tests for ModMenuModel: staging, Apply/Reset, and the cost plan.
#include "../src/menu/ControlsModel.hpp"
#include "../src/menu/ModMenuModel.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); failures++; } } while (0)

static void put(const fs::path& p, const std::string& data) {
    fs::create_directories(p.parent_path());
    std::ofstream(p, std::ios::binary) << data;
}

int main() {
    fs::path root = fs::temp_directory_path() / "fh_menu_test";
    fs::remove_all(root);
    fs::path mods = root / "mods", ini = root / "cfg/mods.ini";

    // art: files only. wide: files + plugin + param override. map: files, touches saves.
    // cheat: plugin only.
    put(root / "www/js/plugins.js", R"(var $plugins = [{"name":"T","status":true,"description":"","parameters":{"k":"a"}}];)");
    put(mods / "art/img/pictures/a.png", "x");
    put(mods / "art/img/pictures/b.png", "x");
    put(mods / "wide/js/plugins.js", R"(var $plugins = [{"name":"T","status":true,"description":"","parameters":{"k":"v"}},{"name":"Full","status":true,"description":"","parameters":{}}];)");
    put(mods / "wide/img/pictures/a.rpgmvp", "x");
    put(mods / "map/data/Map074.json", "x");
    put(mods / "cheat/js/plugins/Win.js", "//");

    ModManager mm;
    mm.scan(mods.string());
    ModMenuModel menu(mm, ini.string());
    CHECK(menu.rows().size() == 4);
    CHECK(!menu.dirty() && !menu.plan().any());

    auto row = [&](const char* id) { for (size_t i = 0; i < menu.rows().size(); i++) if (menu.rows()[i].id == id) return i; return (size_t)99; };

    // --- staging does not touch the manager
    menu.toggle(row("art"));
    CHECK(menu.dirty());
    CHECK(!mm.find("art")->enabled);
    auto p = menu.plan();
    CHECK(p.reloadAssets && !p.restartRuntime && !p.savesWarning);   // art: files only

    menu.toggle(row("cheat"));
    p = menu.plan();
    CHECK(p.reloadAssets && p.restartRuntime);                       // cheat adds a plugin

    menu.toggle(row("map"));
    CHECK(menu.plan().savesWarning);

    // --- reset throws it all away
    menu.reset();
    CHECK(!menu.dirty() && !menu.plan().any());
    CHECK(!menu.rows()[row("art")].enabled);

    // --- apply commits, persists, and the plan clears
    menu.toggle(row("art"));
    menu.toggle(row("wide"));
    CHECK(menu.apply());
    CHECK(mm.find("art")->enabled && mm.find("wide")->enabled);
    CHECK(!menu.dirty() && !menu.plan().any());
    CHECK(mm.extraPlugins().size() == 1);
    CHECK(fs::exists(ini));

    // --- overlaps: art and wide both provide pictures/a (png vs encrypted twin)
    // art loads before wide here (scan order: art, cheat, map, wide)
    auto ov = menu.overlaps(row("art"));
    CHECK(ov.size() == 1 && ov[0].file == "img/pictures/a.png" && ov[0].winner == "wide");
    CHECK(menu.overlaps(row("map")).empty());                        // disabled mod: nothing to show
    // staging a swap flips the winner before anything is applied
    menu.moveDown(row("art"));
    menu.moveDown(row("art"));
    menu.moveDown(row("art"));
    CHECK(menu.rows().back().id == "art");
    ov = menu.overlaps(row("art"));
    CHECK(ov.size() == 1 && ov[0].winner == "art");

    // --- reorder alone: assets reload, runtime restart only because wide has plugins
    p = menu.plan();
    CHECK(p.reloadAssets && p.restartRuntime && !p.savesWarning);
    menu.reset();

    // order change of two file-only mods must not ask for a restart
    menu.toggle(row("cheat"));
    menu.toggle(row("wide"));
    CHECK(menu.apply());
    CHECK(!menu.plan().any());
    menu.toggle(row("wide"));
    menu.moveDown(row("art"));       // art past cheat/map
    menu.reset();
    CHECK(!menu.dirty());

    // --- master switch: off means nothing loads, so the plan is the cost of unloading
    menu.reset();
    menu.setMasterActive(false);
    CHECK(menu.dirty());
    p = menu.plan();
    CHECK(p.reloadAssets && p.restartRuntime);
    CHECK(menu.apply());
    CHECK(!mm.active() && mm.enabledDirs().empty());
    menu.setMasterActive(true);
    CHECK(menu.plan().reloadAssets);                                  // coming back costs the same

    // --- the ini survives: a fresh manager sees the same state
    ModManager fresh;
    fresh.scan(mods.string());
    fresh.loadConfig(ini.string());
    CHECK(!fresh.active());
    CHECK(fresh.find("cheat")->enabled && fresh.find("art")->enabled);

    // --- controls: defaults, swap on conflict, persistence, junk files
    {
        auto cini = (root / "controls.ini").string();
        ControlsModel c(cini);
        c.load();
        CHECK(c.isDefault() && c.button(0) == "A" && c.button(4) == "L");
        c.cycle(0, +1);                                               // Confirm A -> B, so Cancel (B) takes A
        CHECK(c.button(0) == "B" && c.button(1) == "A");
        CHECK(c.save());
        ControlsModel d(cini);
        d.load();
        CHECK(d.button(0) == "B" && d.button(1) == "A" && !d.isDefault());
        CHECK(d.toJson().find("\"ok\":\"B\"") != std::string::npos);
        { std::ofstream f(cini, std::ios::trunc); f << "[controls]\nok=A\ncancel=A\n"; }
        ControlsModel e(cini);
        e.load();
        CHECK(e.isDefault());                                         // one button twice: the file is ignored
    }

    // Language: translations follow it, the 16:9 pictures of a translation only with widescreen on.
    {
        fs::path lm = root / "lmods", lini = root / "cfg/lang.ini";
        put(lm / "ws/js/plugins/fullscreen.js", "//");
        put(root / "languages/fr/data/Map001.json", "x");
        put(root / "languages/fr/widescreen/img/pictures/title.png", "x");
        put(root / "languages/de/data/Map001.json", "x");
        { std::ofstream f(lini, std::ios::trunc); f << "[general]\nactive=1\n\n[mods]\nws=1\n"; }
        auto on = [](ModManager& m, const char* id) { return m.find(id) && m.find(id)->enabled; };

        ModManager a;                                                  // auto, French console: French on, German off
        a.scan(lm.string()); a.loadConfig(lini.string()); a.setSystemLanguage("fr"); a.applyLanguage();
        CHECK(a.language() == "auto" && on(a, "languages/fr") && on(a, "languages/fr/widescreen") && !on(a, "languages/de") && on(a, "ws"));

        ModManager b;                                                  // auto, English console: no translation
        b.scan(lm.string()); b.loadConfig(lini.string()); b.setSystemLanguage("en"); b.applyLanguage();
        CHECK(!on(b, "languages/fr") && !on(b, "languages/fr/widescreen") && !on(b, "languages/de"));

        ModMenuModel menu2(a, lini.string());                          // menu: English, then French without widescreen
        CHECK(menu2.languages().size() == 4 && !menu2.dirty());
        menu2.setLanguage("en");
        CHECK(menu2.dirty());
        size_t ws = 0, fr = 0, frws = 0;
        for (size_t i = 0; i < menu2.rows().size(); i++) {
            if (menu2.rows()[i].id == "ws") ws = i;
            if (menu2.rows()[i].id == "languages/fr") fr = i;
            if (menu2.rows()[i].id == "languages/fr/widescreen") frws = i;
        }
        CHECK(!menu2.rows()[fr].enabled && !menu2.rows()[frws].enabled);
        menu2.setLanguage("fr");
        menu2.toggle(ws);                                              // widescreen off: the 16:9 pictures go too
        CHECK(menu2.rows()[fr].enabled && !menu2.rows()[frws].enabled);
        menu2.reset();
        CHECK(!menu2.dirty() && menu2.language() == "auto");
        menu2.setLanguage("en");
        CHECK(menu2.apply());
        ModManager c;                                                  // saved: language=en survives a restart
        c.scan(lm.string()); c.loadConfig(lini.string()); c.setSystemLanguage("fr"); c.applyLanguage();
        CHECK(c.language() == "en" && !on(c, "languages/fr") && on(c, "ws"));
    }

    fs::remove_all(root);
    std::printf(failures ? "%d FAILED\n" : "menu tests passed\n", failures);
    return failures ? 1 : 0;
}
