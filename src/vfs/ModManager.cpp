#include "ModManager.hpp"
#include "../core/Json.hpp"
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

namespace fs = std::filesystem;

namespace {

bool readText(const fs::path& p, std::string& out) {
    std::ifstream f(p, std::ios::binary);
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

std::string lower(std::string s) {
    for (char& c : s) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return s;
}

bool endsWith(const std::string& s, const char* e) {
    size_t n = std::char_traits<char>::length(e);
    return s.size() >= n && s.compare(s.size() - n, n, e) == 0;
}

// Key for conflict detection: case-folded, and an encrypted twin counts as its plain name.
std::string conflictKey(const std::string& rel) {
    std::string k = lower(rel);
    if (endsWith(k, ".rpgmvp")) return k.substr(0, k.size() - 7) + ".png";
    if (endsWith(k, ".rpgmvo")) return k.substr(0, k.size() - 7) + ".ogg";
    if (endsWith(k, ".rpgmvm")) return k.substr(0, k.size() - 7) + ".m4a";
    return k;
}

// One entry of an RPG Maker MV js/plugins.js ("var $plugins = [ {name, status, description, parameters}, ... ];").
struct PluginJs {
    std::string name, description;
    bool status = true;
    std::vector<std::pair<std::string, std::string>> params;
};

bool readPluginsJs(const fs::path& p, std::vector<PluginJs>& out) {
    std::string text;
    if (!readText(p, text)) return false;
    size_t a = text.find('['), b = text.rfind(']');
    if (a == std::string::npos || b == std::string::npos || b < a) return false;
    Json j;
    std::string err;
    if (!Json::parse(text.substr(a, b - a + 1), j, err) || j.t != Json::Arr) return false;
    for (const Json& e : j.a) {
        PluginJs pj;
        pj.name = e.str("name");
        if (pj.name.empty()) continue;
        pj.description = e.str("description");
        pj.status = e.boolean("status", true);
        if (const Json* pr = e.get("parameters"))
            for (size_t k = 0; k < pr->keys.size(); k++)
                pj.params.emplace_back(pr->keys[k], pr->a[k].t == Json::Str ? pr->a[k].s : "");
        out.push_back(std::move(pj));
    }
    return true;
}

const PluginJs* findPlugin(const std::vector<PluginJs>& v, const std::string& name, int occurrence = 0) {
    for (const PluginJs& p : v) if (p.name == name && occurrence-- == 0) return &p;
    return nullptr;
}

// The port's own plugins (extras/) say "@author fh-nx" in their header: added even when the mod's plugins.js does not list them.
bool portPlugin(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    char buf[2048] = {0};
    f.read(buf, sizeof buf - 1);
    return std::string(buf, (size_t)f.gcount()).find("@author fh-nx") != std::string::npos;
}

// A mod is a folder laid out like the game's www folder, as it is installed on PC. No description file: its plugin
// changes come from its own js/plugins.js, compared with the game's (plugins the game does not have are added, changed
// parameters and on/off states of the game's plugins are applied). A mod without a plugins.js gets every plugin file in
// its js/plugins/ that the game does not list added, switched on; with one, only the port's own plugins are (portPlugin):
// as on PC, a file its plugins.js does not list does not run. `skip` is a sub-folder that is another mod (a translation's
// widescreen/ pictures).
void loadMod(const fs::path& dir, Mod& m, const std::vector<PluginJs>& base, const std::string& skip = "") {
    std::error_code ec;
    for (fs::recursive_directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec)) {
        if (!skip.empty() && it->is_directory(ec) && it->path().filename() == skip && it->path().parent_path() == dir) {
            it.disable_recursion_pending();
            continue;
        }
        if (!it->is_regular_file(ec)) continue;
        std::string name = it->path().filename().string();
        if (name == ".DS_Store" || name == "Thumbs.db") continue;
        std::string rel = it->path().lexically_relative(dir).generic_string();
        std::string l = lower(rel);
        if (l == "js/plugins.js") continue;              // merged into the game's list, never used in its place
        if (l.compare(0, 5, "data/") == 0) m.affectsSaves = true;
        m.files.push_back(std::move(rel));
    }
    std::sort(m.files.begin(), m.files.end());

    std::vector<PluginJs> own;
    bool hasList = readPluginsJs(dir / "js" / "plugins.js", own);
    std::map<std::string, int> seen;
    for (const PluginJs& p : own) {
        int occ = seen[p.name]++;
        const PluginJs* b = findPlugin(base, p.name, occ);
        if (!b) {
            if (!p.status) continue;
            m.plugins.push_back({p.name, p.description, p.params});
            continue;
        }
        ParamOverride ov;
        ov.plugin = p.name;
        ov.occurrence = occ;
        for (const auto& kv : p.params) {
            bool same = false;
            for (const auto& bkv : b->params) if (bkv.first == kv.first) { same = bkv.second == kv.second; break; }
            if (!same) ov.params.push_back(kv);
        }
        if (p.status != b->status) ov.status = p.status ? 1 : 0;
        if (!ov.params.empty() || ov.status >= 0) m.paramOverrides.push_back(std::move(ov));
    }
    for (const std::string& f : m.files) {
        std::string l = lower(f);
        if (l.compare(0, 11, "js/plugins/") != 0 || !endsWith(l, ".js") || l.find('/', 11) != std::string::npos) continue;
        std::string name = f.substr(11, f.size() - 14);
        if (findPlugin(base, name) || findPlugin(own, name)) continue;
        if (hasList && !portPlugin(dir / f)) continue;
        m.plugins.push_back({name, "", {}});
    }
}

} // namespace

size_t ModManager::scan(const std::string& modsDir, const std::string& wwwDir, const std::string& languagesDir) {
    mods_.clear();
    errors_.clear();
    fs::path root = fs::path(modsDir).parent_path();
    std::vector<PluginJs> base;
    readPluginsJs(fs::path(wwwDir.empty() ? (root / "www").string() : wwwDir) / "js" / "plugins.js", base);

    auto subdirs = [](const fs::path& d) {
        std::vector<fs::path> out;
        std::error_code ec;
        for (fs::directory_iterator it(d, ec), end; !ec && it != end; it.increment(ec))
            if (it->is_directory(ec)) out.push_back(it->path());
        std::sort(out.begin(), out.end());
        return out;
    };

    for (const fs::path& d : subdirs(modsDir)) {
        Mod m;
        m.id = m.name = d.filename().string();
        m.dir = d.generic_string();
        loadMod(d, m, base);
        mods_.push_back(std::move(m));
    }

    // Translations: languages/<code>/ (the translation as installed on PC) and languages/<code>/widescreen/ (its pictures
    // made for the Widescreen Mod). Switched by the Language setting, always after the other mods.
    for (const fs::path& d : subdirs(languagesDir.empty() ? root / "languages" : fs::path(languagesDir))) {
        Mod m;
        m.language = lower(d.filename().string());
        m.id = "languages/" + m.language;
        m.name = "Translation (" + m.language + ")";
        m.dir = d.generic_string();
        loadMod(d, m, base, "widescreen");
        Mod w;
        w.language = m.language;
        w.widescreenOnly = true;
        w.id = m.id + "/widescreen";
        w.name = m.name + ", 16:9 pictures";
        mods_.push_back(std::move(m));
        if (fs::is_directory(d / "widescreen")) {
            w.dir = (d / "widescreen").generic_string();
            loadMod(d / "widescreen", w, base);
            mods_.push_back(std::move(w));
        }
    }
    return mods_.size();
}

void ModManager::loadConfig(const std::string& iniPath) {
    std::string text;
    if (!readText(iniPath, text)) return;

    std::vector<std::pair<std::string, bool>> order;
    std::istringstream in(text);
    std::string line;
    bool inMods = false, inGeneral = false;
    while (std::getline(in, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
        if (line.empty() || line[0] == ';' || line[0] == '#') continue;
        if (line[0] == '[') { inMods = line == "[mods]"; inGeneral = line == "[general]"; continue; }
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        if (inGeneral) {
            if (line.compare(0, eq, "active") == 0) active_ = line.substr(eq + 1) != "0";
            else if (line.compare(0, eq, "language") == 0) setLanguage(line.substr(eq + 1));
            continue;
        }
        if (!inMods) continue;
        order.emplace_back(line.substr(0, eq), line.substr(eq + 1) == "1");
    }

    std::vector<Mod> sorted;
    for (auto& [id, on] : order) {
        auto it = std::find_if(mods_.begin(), mods_.end(), [&](const Mod& m) { return m.id == id; });
        if (it == mods_.end()) continue;
        it->enabled = on;
        sorted.push_back(std::move(*it));
        mods_.erase(it);
    }
    for (Mod& m : mods_) sorted.push_back(std::move(m));   // new mods: disabled, at the end
    mods_ = std::move(sorted);
    translationsLast();
}

void ModManager::translationsLast() {
    std::stable_partition(mods_.begin(), mods_.end(), [](const Mod& m) { return m.language.empty(); });
}

bool ModManager::saveConfig(const std::string& iniPath) const {
    std::error_code ec;
    fs::create_directories(fs::path(iniPath).parent_path(), ec);
    std::string tmp = iniPath + ".tmp";
    {
        std::ofstream f(tmp, std::ios::binary | std::ios::trunc);
        if (!f) return false;
        f << "[general]\nactive=" << (active_ ? '1' : '0') << "\nlanguage=" << language_ << "\n\n[mods]\n";
        for (const Mod& m : mods_)
            if (m.language.empty()) f << m.id << '=' << (m.enabled ? '1' : '0') << '\n';   // translations follow language=
        if (!f) return false;
    }
    fs::rename(tmp, iniPath, ec);     // an interrupted write must not leave a half-written ini
    if (ec) {                         // FAT (the Switch's SD card) cannot rename over an existing file
        std::error_code ec2;
        fs::remove(iniPath, ec2);
        ec.clear();
        fs::rename(tmp, iniPath, ec);
    }
    return !ec;
}

bool ModManager::isWidescreen(const Mod& m) {
    for (const PluginEntry& p : m.plugins) if (p.name == "fullscreen") return true;
    return false;
}

bool ModManager::languageWants(const Mod& m, const std::string& lang, bool widescreenOn) {
    return m.language == lang && (!m.widescreenOnly || widescreenOn);
}

void ModManager::applyLanguage() {
    bool ws = false;
    for (const Mod& m : mods_) if (m.enabled && isWidescreen(m)) ws = true;
    std::string lang = effectiveLanguage();
    for (Mod& m : mods_) if (!m.language.empty()) m.enabled = languageWants(m, lang, ws);
}

Mod* ModManager::find(const std::string& id) {
    for (Mod& m : mods_) if (m.id == id) return &m;
    return nullptr;
}

bool ModManager::setEnabled(const std::string& id, bool on) {
    Mod* m = find(id);
    if (!m) return false;
    m->enabled = on;
    return true;
}

bool ModManager::move(size_t index, int delta) {
    if (index >= mods_.size()) return false;
    long to = (long)index + delta;
    if (to < 0 || to >= (long)mods_.size()) return false;
    std::swap(mods_[index], mods_[(size_t)to]);
    return true;
}

void ModManager::apply(const std::vector<std::pair<std::string, bool>>& order) {
    std::vector<Mod> sorted;
    for (const auto& [id, on] : order) {
        auto it = std::find_if(mods_.begin(), mods_.end(), [&](const Mod& m) { return m.id == id; });
        if (it == mods_.end()) continue;
        it->enabled = on;
        sorted.push_back(std::move(*it));
        mods_.erase(it);
    }
    for (Mod& m : mods_) sorted.push_back(std::move(m));
    mods_ = std::move(sorted);
    translationsLast();
}

std::vector<std::string> ModManager::enabledDirs() const {
    std::vector<std::string> out;
    if (!active_) return out;
    for (const Mod& m : mods_) if (m.enabled) out.push_back(m.dir);
    return out;
}

std::vector<PluginEntry> ModManager::extraPlugins() const {
    std::vector<PluginEntry> out;
    if (!active_) return out;
    for (const Mod& m : mods_)
        if (m.enabled) out.insert(out.end(), m.plugins.begin(), m.plugins.end());
    return out;
}

std::vector<ParamOverride> ModManager::paramOverrides() const {
    std::vector<ParamOverride> out;
    if (!active_) return out;
    for (const Mod& m : mods_)
        if (m.enabled) out.insert(out.end(), m.paramOverrides.begin(), m.paramOverrides.end());
    return out;
}

std::vector<ModManager::Conflict> ModManager::conflicts() const {
    std::map<std::string, Conflict> by;
    for (const Mod& m : mods_) {
        if (!m.enabled) continue;
        for (const std::string& f : m.files) {
            std::string key = conflictKey(f);
            Conflict& c = by[key];
            if (c.file.empty()) c.file = key;
            c.mods.push_back(m.id);
        }
    }
    std::vector<Conflict> out;
    for (auto& [k, c] : by) if (c.mods.size() > 1) out.push_back(std::move(c));
    return out;
}
