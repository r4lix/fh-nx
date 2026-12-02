#pragma once
#include <functional>
#include <string>
#include <vector>

// Port settings kept in settings.ini (next to mods.ini). Changes are saved at once and handed to the host through onChange.
class SettingsModel {
public:
    struct CpuOption { int mhz; const char* label; };
    static const std::vector<CpuOption>& cpuOptions();     // 0 = the console's own clock
    static constexpr int kAutoCpu = -1;                   // step up only while the game needs it (host/src/cpu_boost.c)
    static constexpr int kOffCpu = -2;                    // never touch the clock (host: CPU_BOOST_OFF)
    static constexpr int kDefaultCpuMhz = kAutoCpu;

    explicit SettingsModel(std::string iniPath) : ini_(std::move(iniPath)) {}
    void load();
    bool save() const;

    int cpuMhz() const { return cpuMhz_; }
    void cycleCpu(int dir);                                // next/previous option, saves, calls onChange
    std::function<void(int mhz)> onCpuChange;

    // 16:9 game area (1110x624 instead of 816x624). The resolution is set when the game boots: takes effect at the next start.
    bool widescreen() const { return widescreen_; }
    void toggleWidescreen();

    // Performance overlay over the game (fps, frame times, memory, map). Applied at once.
    bool overlay() const { return overlay_; }
    void toggleOverlay();

private:
    std::string ini_;
    int cpuMhz_ = kDefaultCpuMhz;
    bool widescreen_ = false;
    bool overlay_ = false;
};
