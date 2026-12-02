#include "SettingsModel.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>

const std::vector<SettingsModel::CpuOption>& SettingsModel::cpuOptions() {
    static const std::vector<CpuOption> o = {
        {-1, "Auto (only when needed)"}, {0, "Console default"}, {kOffCpu, "Off (game never touches clocks)"}, {1224, "1224 MHz"}, {1428, "1428 MHz"}, {1581, "1581 MHz"}, {1700, "1700 MHz"}, {1785, "1785 MHz"},
    };
    return o;
}

void SettingsModel::load() {
    cpuMhz_ = kDefaultCpuMhz;
    widescreen_ = false;
    overlay_ = false;
    bool v2 = false;
    std::ifstream f(ini_);
    std::string line;
    while (std::getline(f, line)) {
        if (line.rfind("cpu_mhz=", 0) == 0) cpuMhz_ = std::max(kOffCpu, std::atoi(line.c_str() + 8));
        else if (line.rfind("cpu_v2=", 0) == 0) v2 = true;
        else if (line.rfind("widescreen=", 0) == 0) widescreen_ = std::atoi(line.c_str() + 11) != 0;
        else if (line.rfind("overlay=", 0) == 0) overlay_ = std::atoi(line.c_str() + 8) != 0;
    }
    if (!v2 && cpuMhz_ == 1700) cpuMhz_ = kAutoCpu;    // 1700 was the default before Auto existed
}

bool SettingsModel::save() const {
    std::string tmp = ini_ + ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        if (!f) return false;
        f << "[settings]\n# CPU clock while the game has focus: -1 = auto (steps up only while the game needs it), 0 = console default,\n"
             "# -2 = off (the game never touches clocks: no clock manager / clkrst session),\n"
             "# else MHz (the clock service picks the nearest rate)\n";
        f << "cpu_mhz=" << cpuMhz_ << "\n";
        f << "cpu_v2=1\n";
        f << "# 1: 16:9 game area (1110x624), read when the game starts\n";
        f << "widescreen=" << (widescreen_ ? 1 : 0) << "\n";
        f << "# 1: performance overlay (fps, frame times, memory, map)\n";
        f << "overlay=" << (overlay_ ? 1 : 0) << "\n";
        if (!f) return false;
    }
    std::remove(ini_.c_str());                     // FAT: rename does not replace
    return std::rename(tmp.c_str(), ini_.c_str()) == 0;
}

void SettingsModel::cycleCpu(int dir) {
    const auto& o = cpuOptions();
    int n = (int)o.size(), cur = 0;
    for (int i = 0; i < n; i++)
        if (o[i].mhz == cpuMhz_) cur = i;
    cpuMhz_ = o[((cur + dir) % n + n) % n].mhz;
    save();
    if (onCpuChange) onCpuChange(cpuMhz_);
}

void SettingsModel::toggleWidescreen() {
    widescreen_ = !widescreen_;
    save();
}

void SettingsModel::toggleOverlay() {
    overlay_ = !overlay_;
    save();
}
