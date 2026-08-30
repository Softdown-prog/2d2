#include "game/scripting/ScriptRuntime.hpp"

#include <lua.hpp>

#include <cmath>
#include <limits>

namespace wg::game::scripting {

namespace {

bool readIntegerField(lua_State* state, const char* name, int& destination, std::string& error)
{
    lua_getfield(state, -1, name);
    int isNumber = 0;
    const auto value = lua_tointegerx(state, -1, &isNumber);
    lua_pop(state, 1);
    if (isNumber == 0 || value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max()) {
        error = std::string { "Lua character stat '" } + name + "' must be an integer";
        return false;
    }
    destination = static_cast<int>(value);
    return true;
}

bool validate(const CharacterStats& stats, std::string& error)
{
    if (stats.maximumHp <= 0 || stats.hp < 0 || stats.hp > stats.maximumHp) {
        error = "Lua character HP must be between zero and maximum_hp";
        return false;
    }
    if (stats.maximumMana < 0 || stats.mana < 0 || stats.mana > stats.maximumMana) {
        error = "Lua character mana must be between zero and maximum_mana";
        return false;
    }
    if (stats.attack < 0 || stats.defense < 0 || stats.magicPower < 0 || stats.magicDefense < 0) {
        error = "Lua character combat attributes cannot be negative";
        return false;
    }
    return true;
}

} // namespace

ScriptRuntime::~ScriptRuntime()
{
    shutdown();
}

bool ScriptRuntime::initialize()
{
    shutdown();
    error_.clear();
    state_ = luaL_newstate();
    if (state_ == nullptr) {
        error_ = "Could not create Lua state";
        return false;
    }
    luaL_openlibs(state_);
    return true;
}

bool ScriptRuntime::loadFile(const std::filesystem::path& path)
{
    error_.clear();
    if (state_ == nullptr) {
        error_ = "Lua runtime has not been initialized";
        return false;
    }
    if (luaL_loadfilex(state_, path.string().c_str(), nullptr) != LUA_OK
        || lua_pcall(state_, 0, 0, 0) != LUA_OK) {
        const char* message = lua_tostring(state_, -1);
        error_ = "Could not load Lua script '" + path.string() + "': "
            + (message == nullptr ? "unknown Lua error" : message);
        lua_pop(state_, 1);
        return false;
    }
    return true;
}

std::optional<CharacterStats> ScriptRuntime::createCharacterStats(const std::string_view factoryName)
{
    error_.clear();
    if (state_ == nullptr) {
        error_ = "Lua runtime has not been initialized";
        return std::nullopt;
    }

    lua_getglobal(state_, std::string { factoryName }.c_str());
    if (!lua_isfunction(state_, -1)) {
        error_ = "Lua character factory '" + std::string { factoryName } + "' was not found";
        lua_pop(state_, 1);
        return std::nullopt;
    }
    if (lua_pcall(state_, 0, 1, 0) != LUA_OK) {
        const char* message = lua_tostring(state_, -1);
        error_ = "Lua character factory failed: "
            + std::string { message == nullptr ? "unknown Lua error" : message };
        lua_pop(state_, 1);
        return std::nullopt;
    }
    if (!lua_istable(state_, -1)) {
        error_ = "Lua character factory must return a table";
        lua_pop(state_, 1);
        return std::nullopt;
    }

    CharacterStats stats;
    const bool isComplete = readIntegerField(state_, "maximum_hp", stats.maximumHp, error_)
        && readIntegerField(state_, "hp", stats.hp, error_)
        && readIntegerField(state_, "maximum_mana", stats.maximumMana, error_)
        && readIntegerField(state_, "mana", stats.mana, error_)
        && readIntegerField(state_, "attack", stats.attack, error_)
        && readIntegerField(state_, "defense", stats.defense, error_)
        && readIntegerField(state_, "magic_power", stats.magicPower, error_)
        && readIntegerField(state_, "magic_defense", stats.magicDefense, error_);
    lua_pop(state_, 1);
    if (!isComplete || !validate(stats, error_)) return std::nullopt;
    return stats;
}

void ScriptRuntime::shutdown() noexcept
{
    if (state_ != nullptr) lua_close(state_);
    state_ = nullptr;
}

} // namespace wg::game::scripting
