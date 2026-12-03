// Draws the real menu over a real mods folder (argv[1]) and mods.ini (argv[2]) through every tab, to reproduce
// menu crashes seen on the console. Not part of `make test`.
#include "../src/menu/ModMenuUi.hpp"
#include "../src/menu/SettingsModel.hpp"
#include <cstdio>

int main(int argc, char** argv) {
    if (argc < 3) { std::printf("repro_ui <mods dir> <mods.ini>\n"); return 2; }
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.Fonts->AddFontDefault();
    unsigned char* px; int w, h;
    io.Fonts->GetTexDataAsRGBA32(&px, &w, &h);
    ModManager mm;
    std::printf("scan: %zu mods\n", mm.scan(argv[1]));
    mm.loadConfig(argv[2]);
    mm.setSystemLanguage(argc > 3 ? argv[3] : "en");
    mm.applyLanguage();
    for (const Mod& m : mm.mods()) std::printf("  %s enabled=%d lang=%s files=%zu\n", m.id.c_str(), m.enabled, m.language.c_str(), m.files.size());
    ModMenuModel model(mm, "repro_mods.ini");
    SettingsModel settings("repro_settings.ini");
    ModMenuUi ui(model, nullptr, &settings);
    for (int tab = 0; tab < 6; tab++) {
        for (int f = 0; f < 3; f++) {
            io.DisplaySize = ImVec2(1280, 720); io.DeltaTime = 1.f / 60.f;
            ImGui::NewFrame();
            ui.draw({"Fear & Hunger", "status"}, ImVec2(1280, 720));
            ImGui::Render();
        }
        std::printf("tab step %d drawn\n", tab);
        ui.stepTab(1);
    }
    std::printf("ok\n");
    ImGui::DestroyContext();
    return 0;
}
