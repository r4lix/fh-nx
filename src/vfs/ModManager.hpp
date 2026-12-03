#pragma once
#include <string>
#include <utility>
#include <vector>

// A plugin a mod adds to the game's plugin list (same shape as an entry in js/plugins.js).
struct PluginEntry {
    std::string name;
    std::string description;
    std::vector<std::pair<std::string, std::string>> params;
};

// Changes to parameters of a plugin that is already in the game (e.g. a widescreen mod
// resizing TerraxLighting). Applied over the base plugins.js entry; later mods win.
struct ParamOverride {
    std::string plugin;
    int status = -1;           // -1 unchanged, 0 off, 1 on
    int occurrence = 0;        // which entry of that name (plugins.js may list a plugin twice, e.g. YEP_ItemCore)
    std::vector<std::pair<std::string, std::string>> params;
};

struct Mod {
    std::string id;            // folder name; also the key in mods.ini
    std::string dir;           // absolute path to the mod folder
    std::string name;          // shown in the menu: the folder name
    bool enabled = false;
    bool affectsSaves = false; // has data/ files: menu warns before toggling, they change data existing saves rely on
    std::string language;      // a translation ("fr"...): switched by the Language setting, not by hand
    bool widescreenOnly = false; // only used together with a widescreen mod (e.g. a translation's 16:9 pictures)
    std::vector<PluginEntry> plugins;
    std::vector<ParamOverride> paramOverrides;
    std::vector<std::string> files;   // files the mod overrides, relative to its root
};

// Finds mods (any folder under <modsDir>, laid out like www) and translations (<root>/languages/<code>/) and keeps their enabled state and load order.
// Load order is list order; later mods win file conflicts.
class ModManager {
public:
    struct Conflict {
        std::string file;                 // case-folded logical path, plain-asset spelling
        std::vector<std::string> mods;    // ids of the enabled mods providing it, load order
    };

    // Returns the number of mods found. wwwDir / languagesDir default to www/ and languages/ next to modsDir; the game's
    // js/plugins.js is what each mod's own plugins.js is compared with.
    size_t scan(const std::string& modsDir, const std::string& wwwDir = "", const std::string& languagesDir = "");

    // mods.ini: an optional "[general]" section (active=0|1) and a "[mods]" section of "<id>=<0|1>" lines, in load order. Missing ids are
    // dropped, new mods are appended disabled.
    void loadConfig(const std::string& iniPath);
    bool saveConfig(const std::string& iniPath) const;

    std::vector<Mod>& mods() { return mods_; }
    const std::vector<Mod>& mods() const { return mods_; }
    const std::vector<std::string>& errors() const { return errors_; }

    Mod* find(const std::string& id);
    bool setEnabled(const std::string& id, bool on);
    bool move(size_t index, int delta);   // swaps with the neighbour in that direction

    // Master switch (the "Mods active" checkbox): off means a vanilla run, nothing below
    // returns any mod content. Per-mod enabled flags are kept so turning it back on restores them.
    bool active() const { return active_; }
    void setActive(bool on) { active_ = on; }

    // Language (mods.ini [general] language=): "auto" follows the console's language (setSystemLanguage), "en" is the game
    // as shipped, anything else turns on the translation in languages/<code>/ (its widescreen/ pictures only together
    // with an enabled widescreen mod) and turns the other translations off.
    const std::string& language() const { return language_; }
    void setLanguage(const std::string& l) { language_ = l.empty() ? "auto" : l; }
    void setSystemLanguage(const std::string& l) { systemLanguage_ = l; }
    const std::string& systemLanguage() const { return systemLanguage_; }
    std::string effectiveLanguage() const { return language_ == "auto" ? systemLanguage_ : language_; }
    void applyLanguage();
    static bool isWidescreen(const Mod& m);                        // the PC Widescreen Mod: adds the "fullscreen" plugin
    static bool languageWants(const Mod& m, const std::string& lang, bool widescreenOn);

    // Set order and enabled flags in one go. `order` lists mod ids, first = lowest priority;
    // ids not in `order` keep their relative order after it, unknown ids are ignored.
    void apply(const std::vector<std::pair<std::string, bool>>& order);

    std::vector<std::string> enabledDirs() const;         // for Vfs::setMods
    std::vector<PluginEntry> extraPlugins() const;        // appended to the base plugin list
    std::vector<ParamOverride> paramOverrides() const;    // enabled mods' overrides, load order
    std::vector<Conflict> conflicts() const;

private:
    void translationsLast();   // translations always load after the other mods, a translation before its widescreen/ part
    std::vector<Mod> mods_;
    std::vector<std::string> errors_;
    bool active_ = true;
    std::string language_ = "auto", systemLanguage_ = "en";
};
