#pragma once

// Optional title-owned source/mask storage. Empty path retains the legacy
// configuration byte-for-byte. The host supplies the path before F1 starts;
// neither the codec nor the renderer knows title names or texture identities.
#include "ship/config/ConfigPersistence.h"
#include "fast/extension/graphics_settings_persistence.h"
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <nlohmann/json.hpp>

namespace Fast::Extension {

class TitleGrassRulesFile {
public:
    void SetPath(std::filesystem::path path) {
        std::scoped_lock lock(mMutex);
        mPath = std::move(path);
    }
    [[nodiscard]] std::filesystem::path Path() const {
        std::scoped_lock lock(mMutex);
        return mPath;
    }
    // The rules the title ships, active until the player authors their own.
    // Kept in the codec's own form, so Store can tell them from edited ones.
    void SetDefaults(const std::optional<nlohmann::json>& rules) {
        nlohmann::json defaults;
        if (rules) {
            const auto decoded = DeserializeGraphicsSettings(
                {{"SchemaVersion", kGraphicsSettingsSchemaVersion}, {"Grass", *rules}}, {});
            const auto grass = SerializeGraphicsSettings(decoded.Value).at("Grass");
            defaults = {{"Sources", grass.at("Sources")}, {"Masks", grass.at("Masks")}};
        }
        std::scoped_lock lock(mMutex);
        mDefaults = std::move(defaults);
    }
    // Overlay only content, never quality, lighting, budget or interaction.
    bool Load(nlohmann::json& root) const {
        const auto path = Path();
        if (path.empty()) return false;
        const auto defaults = Defaults();
        const bool exists = std::filesystem::exists(path);
        if (!exists && defaults.is_null()) return false;
        const auto file = exists ? Read(path) : nlohmann::json::object();
        // An empty file without the authored mark predates the shipped rules.
        if (!defaults.is_null() && !Authored(file)) {
            for (const auto* block : {"Grass", "GrassSavedPreset"})
                for (const auto* key : {"Sources", "Masks"})
                    root["Graphics"][block][key] = defaults.at(key);
            return true;
        }
        for (const auto* block : {"Grass", "GrassSavedPreset"})
            for (const auto* key : {"Sources", "Masks"})
                root["Graphics"][block][key] = file.at(block).at(key);
        return true;
    }
    // Apply AFTER the host's legacy/schema migration: the sidecar is always
    // current-format content, even beside an old or not-yet-created config.
    void LoadSettings(GraphicsSettingsLoadResult& settings) const {
        if (settings.UnsupportedFutureVersion || Path().empty()) return;
        // A new namespace starts empty, not by importing another title's edited
        // legacy rules. Retain those in the host document for its legacy owner.
        // Corrupt sidecars also leave an empty, fail-closed active rule set.
        settings.Value.Grass.Rules.clear(); settings.Value.Grass.Masks.clear();
        settings.Value.GrassSavedPreset.Rules.clear(); settings.Value.GrassSavedPreset.Masks.clear();
        nlohmann::json root{{"Graphics", SerializeGraphicsSettings(settings.Value)}};
        if (!Load(root)) return;
        const auto decoded = DeserializeGraphicsSettings(root.at("Graphics"), settings.Value);
        settings.Value.Grass.Rules = decoded.Value.Grass.Rules;
        settings.Value.Grass.Masks = decoded.Value.Grass.Masks;
        settings.Value.GrassSavedPreset.Rules = decoded.Value.GrassSavedPreset.Rules;
        settings.Value.GrassSavedPreset.Masks = decoded.Value.GrassSavedPreset.Masks;
        settings.Issues.insert(settings.Issues.end(), decoded.Issues.begin(), decoded.Issues.end());
        settings.NeedsRewrite |= !settings.Found;
        settings.Found = true;
    }
    // Save the sidecar atomically before the host config. Keep that config's
    // legacy rules so another title using the same file cannot lose its work.
    // A partial host save is reported as failed and is safe to retry.
    bool Store(const nlohmann::json& graphics, const nlohmann::json& previousRoot,
               nlohmann::json& hostGraphics) const {
        hostGraphics = graphics;
        const auto path = Path();
        if (path.empty()) return true;
        try {
            // Never overwrite an unreadable/future-version authoring file.
            nlohmann::json file = std::filesystem::exists(path) ? Read(path)
                : nlohmann::json{{"schema", "triaevum.grass-rules"}, {"version", 1}};
            const auto defaults = Defaults();
            // Unedited shipped rules are not copied: the file stays empty and
            // later versions of the shipped rules keep reaching the player.
            bool shipped = !defaults.is_null();
            for (const auto* block : {"Grass", "GrassSavedPreset"})
                for (const auto* key : {"Sources", "Masks"})
                    shipped = shipped && graphics.at(block).at(key) == defaults.at(key);
            if (!defaults.is_null()) file["authored"] = !shipped;
            for (const auto* block : {"Grass", "GrassSavedPreset"}) {
                for (const auto* key : {"Sources", "Masks"}) {
                    file[block][key] = shipped ? nlohmann::json::array() : graphics.at(block).at(key);
                    const auto old = previousRoot.value("Graphics", nlohmann::json::object());
                    const auto section = old.value(block, nlohmann::json::object());
                    hostGraphics[block][key] = section.value(key, nlohmann::json::array());
                }
            }
            const auto text = file.dump(2) + "\n";
            if (text.size() > 4U * 1024U * 1024U) return false;
            if (!path.parent_path().empty()) std::filesystem::create_directories(path.parent_path());
            return Ship::WriteConfigFileAtomically(path, text).Success;
        } catch (const std::exception&) { return false; }
    }
private:
    [[nodiscard]] nlohmann::json Defaults() const {
        std::scoped_lock lock(mMutex);
        return mDefaults;
    }
    static bool Authored(const nlohmann::json& file) {
        if (file.value("authored", false)) return true;
        for (const auto* block : {"Grass", "GrassSavedPreset"})
            for (const auto* key : {"Sources", "Masks"})
                if (file.contains(block) && !file.at(block).at(key).empty()) return true;
        return false;
    }
    static nlohmann::json Read(const std::filesystem::path& path) {
        if (std::filesystem::file_size(path) > 4U * 1024U * 1024U)
            throw std::runtime_error("grass rule file too large: " + path.string());
        std::ifstream stream(path, std::ios::binary);
        auto file = nlohmann::json::parse(stream);
        if (file.value("schema", "") != "triaevum.grass-rules" || file.value("version", 0) != 1)
            throw std::runtime_error("unsupported grass rule file: " + path.string());
        for (const auto* block : {"Grass", "GrassSavedPreset"})
            for (const auto* key : {"Sources", "Masks"})
                if (!file.at(block).at(key).is_array() || file.at(block).at(key).size() > 256)
                    throw std::runtime_error("invalid grass rule array: " + path.string());
        return file;
    }
    mutable std::mutex mMutex;
    std::filesystem::path mPath;
    nlohmann::json mDefaults;
};

// One running title, installed before the persistence port takes its snapshot.
inline TitleGrassRulesFile& ActiveTitleGrassRulesFile() {
    static TitleGrassRulesFile file;
    return file;
}
} // namespace Fast::Extension
