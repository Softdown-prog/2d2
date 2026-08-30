#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

struct lua_State;

namespace wg::game::scripting {

// The initial script-owned values for a controllable character.  These are
// intentionally passive for now: combat and resource spending are future
// gameplay systems, not part of the rendering prototype.
struct CharacterStats {
    int maximumHp { 0 };
    int hp { 0 };
    int maximumMana { 0 };
    int mana { 0 };
    int attack { 0 };
    int defense { 0 };
    int magicPower { 0 };
    int magicDefense { 0 };
};

class ScriptRuntime final {
public:
    ScriptRuntime() = default;
    ~ScriptRuntime();

    ScriptRuntime(const ScriptRuntime&) = delete;
    ScriptRuntime& operator=(const ScriptRuntime&) = delete;

    [[nodiscard]] bool initialize();
    [[nodiscard]] bool loadFile(const std::filesystem::path& path);
    [[nodiscard]] std::optional<CharacterStats> createCharacterStats(std::string_view factoryName);
    void shutdown() noexcept;

    [[nodiscard]] const std::string& error() const noexcept { return error_; }

private:
    lua_State* state_ { nullptr };
    std::string error_;
};

} // namespace wg::game::scripting
