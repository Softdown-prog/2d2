#include "engine/animation/Animation.hpp"
#include "engine/animation/Animator.hpp"
#include "engine/graphics/Camera.hpp"
#include "engine/graphics/VisualEffects.hpp"
#include "engine/physics/PhysicsWorld.hpp"
#include "game/rpg/Rpg.hpp"
#include "game/scripting/ScriptRuntime.hpp"

#include <nlohmann/json.hpp>

#include <cstdlib>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <unordered_map>
#include <string>

namespace {

int failures = 0;

void expect(const bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

wg::engine::Animation animation(const bool loop)
{
    wg::engine::Animation result;
    result.fps = 2.0F;
    result.loop = loop;
    result.frames = {{1, "one.png", 0.0F, 0.0F, 1.0F}, {2, "two.png", 0.0F, 0.0F, 1.0F}};
    return result;
}

} // namespace

int main()
{
    using namespace wg::engine;
    expect(directionFromString("se") == Direction::SouthEast, "direction se parses");
    expect(!directionFromString("up"), "unsupported direction is rejected");
    expect(std::string { toString(Direction::NorthWest) } == "nw", "direction serializes");

    const nlohmann::json json = {
        {"character", "hero_01"}, {"variant", "mounted"}, {"animation", "ride"},
        {"direction", "se"}, {"fps", 8}, {"loop", true},
        {"canvas", {{"width", 256}, {"height", 256}}},
        {"origin", {{"x", 128}, {"y", 224}}},
        {"frames", {{{"index", 1}, {"file", "hero.png"}, {"offset_x", 0}, {"offset_y", 0}, {"scale", 0.1}}}}
    };
    std::string error;
    const auto parsed = Animation::fromJson(json, error);
    expect(parsed.has_value(), "animation JSON parses: " + error);
    expect(parsed && parsed->direction == Direction::SouthEast, "parsed direction is retained");
    expect(parsed && parsed->frames.size() == 1, "parsed frame is retained");

    Camera camera;
    camera.setViewport(1280, 720);
    camera.follow(100.0F, 50.0F);
    const auto center = camera.worldToScreen(100.0F, 50.0F);
    expect(center.x == 640.0F && center.y == 360.0F, "camera centers its follow target");
    expect(camera.isVisible(100.0F, 50.0F), "camera accepts its centre as visible");
    expect(!camera.isVisible(-1000.0F, -1000.0F), "camera culls distant world points");
    camera.follow(0.0F, 0.0F);
    camera.setProjection(ProjectionMode::TopDown, 32.0F, 32.0F);
    const auto topDownPoint = camera.worldToScreen(1.0F, 0.0F);
    expect(topDownPoint.x == 672.0F && topDownPoint.y == 360.0F,
           "camera projects logical world coordinates to a top-down screen plane");
    const auto recoveredPoint = camera.screenToWorld(topDownPoint.x, topDownPoint.y);
    expect(std::abs(recoveredPoint.x - 1.0F) < 0.001F && std::abs(recoveredPoint.y) < 0.001F,
           "camera inverts the top-down projection for future picking");
    camera.setZoom(2.0F);
    expect(camera.worldToScreen(1.0F, 0.0F).x == 704.0F,
           "camera zoom scales the top-down projection around its follow point");

    const auto hostileStatus = VisualEffects::compose({1.0F, 1.0F, 1.0F, 1.0F, 1.0F,
                                                        1.0F, 1.0F, 1.0F, 1.0F}, 0.25F);
    expect(hostileStatus.opacity < 1.0F, "visual effects apply invisibility alpha");
    expect(hostileStatus.glowStrength > 0.0F, "visual effects create magical or lava glow");
    expect(hostileStatus.outlineThickness > 0.0F, "visual effects create a selected outline");
    const auto sceneEffects = VisualEffects::composeScene(1.0F, 1.0F);
    expect(sceneEffects.nightOpacity > 0.0F && sceneEffects.fogOpacity > 0.0F,
           "scene visual effects expose night and fog overlays");

    wg::game::rpg::Character rpgCharacter {42};
    rpgCharacter.attributes().setBase(wg::game::rpg::Attribute::MaximumHp, 100.0F);
    rpgCharacter.attributes().setBase(wg::game::rpg::Attribute::MaximumMana, 50.0F);
    rpgCharacter.attributes().setBase(wg::game::rpg::Attribute::Speed, 100.0F);
    rpgCharacter.resources() = {100.0F, 50.0F};
    rpgCharacter.progression().level = 10;
    rpgCharacter.progression().vocation = "knight";
    rpgCharacter.skills().addExperience("sword", 35);
    expect(rpgCharacter.skills().find("sword") && rpgCharacter.skills().find("sword")->experience == 35,
           "skills keep progression independent from character level");

    wg::game::rpg::ConditionSystem conditions;
    conditions.apply(rpgCharacter, {"haste", wg::game::rpg::ConditionType::Haste, 1.0F, 1.0F,
                                    {{"", wg::game::rpg::Attribute::Speed, 50.0F, 0.0F}}});
    expect(rpgCharacter.attributes().effective(wg::game::rpg::Attribute::Speed) == 150.0F,
           "temporary haste changes effective speed without changing base speed");
    conditions.tick(rpgCharacter, 1.0F);
    expect(rpgCharacter.attributes().base(wg::game::rpg::Attribute::Speed) == 100.0F
               && rpgCharacter.attributes().effective(wg::game::rpg::Attribute::Speed) == 100.0F,
           "expired condition restores the effective attribute");

    wg::game::rpg::ItemSystem items;
    items.registerDefinition({"training_sword", wg::game::rpg::ItemType::Equipment, 4.0F, false, 1, 25, 0, 0,
                              {5, {"knight"}}, "", {{"", wg::game::rpg::Attribute::Strength, 2.0F, 0.0F}}});
    items.registerDefinition({"coin", wg::game::rpg::ItemType::Currency, 0.1F, true, 10, 1, 0, 0, {}, "", {}});
    wg::game::rpg::EquipmentSystem equipment;
    std::string rpgError;
    expect(equipment.equip(rpgCharacter, wg::game::rpg::EquipmentSlot::Weapon,
                           {1, "training_sword", 1, 0, 0}, items, rpgError),
           "equipment applies generic item attribute modifiers");
    expect(rpgCharacter.attributes().effective(wg::game::rpg::Attribute::Strength) == 2.0F,
           "equipped item modifies effective attributes");
    static_cast<void>(equipment.unequip(rpgCharacter, wg::game::rpg::EquipmentSlot::Weapon));
    expect(rpgCharacter.attributes().effective(wg::game::rpg::Attribute::Strength) == 0.0F,
           "unequipping removes equipment modifiers");

    wg::game::rpg::Container backpack {1, wg::game::rpg::ContainerType::Backpack, 2, 5.0F, {}};
    wg::game::rpg::InventorySystem inventory;
    expect(inventory.insert(backpack, {2, "coin", 15, 0, 0}, items, rpgError),
           "a reusable container splits stackable items across slots");
    const auto removedCoins = inventory.remove(backpack, 0, 5, rpgError);
    expect(removedCoins && removedCoins->amount == 5, "container removes partial stacks");

    wg::game::rpg::SpellSystem spells;
    spells.registerDefinition({"minor_heal", 10.0F, 2.0F, 5, {"knight"}, 0.0F,
                                wg::game::rpg::SpellTarget::Self, "heal.lua"});
    expect(spells.cast(rpgCharacter, "minor_heal", 10.0).accepted,
           "spell system validates requirements and consumes mana");
    expect(!spells.cast(rpgCharacter, "minor_heal", 11.0).accepted,
           "spell system keeps authoritative per-caster cooldowns");

    wg::game::rpg::CombatSystem combat;
    expect(combat.applyDamage(rpgCharacter, 30.0F) == 30.0F && rpgCharacter.resources().hp == 70.0F,
           "combat foundation applies bounded damage");
    expect(combat.heal(rpgCharacter, 100.0F) == 30.0F && rpgCharacter.resources().hp == 100.0F,
           "combat foundation heals only to effective maximum HP");

    wg::game::rpg::EconomySystem economy;
    wg::game::rpg::Wallet merchant;
    expect(economy.add(rpgCharacter.wallet(), "gold", 25) && economy.transfer(rpgCharacter.wallet(), merchant, "gold", 10)
               && merchant.balances["gold"] == 10,
           "economy moves abstract currencies without premium-currency coupling");

    wg::game::rpg::Pet pet {99, rpgCharacter.id(), 1, 0, {0.0F, 0.0F}, 10.0F,
                             wg::game::rpg::PetState::Follow, "walk"};
    wg::game::rpg::PetSystem pets;
    expect(pets.followDirection(pet, {20.0F, 0.0F}).x > 0.9F,
           "pets are independent entities with follow steering");

    wg::game::rpg::ChatSystem chat;
    wg::game::rpg::ChatPolicy policy;
    double lastMessageTime = -1.0;
    expect(chat.accept({rpgCharacter.id(), std::nullopt, wg::game::rpg::ChatChannel::Say, "hello", 1.0},
                        policy, lastMessageTime, rpgError),
           "chat foundation preserves sender, receiver and channel metadata");

    physics::PhysicsWorld physics;
    const auto colliderId = physics.addStaticCollider({{5.0F, 0.0F}, {1.0F, 4.0F}});
    physics::KinematicBody body;
    body.halfExtents = {1.0F, 1.0F};
    body.velocity = {10.0F, 3.0F};
    physics.move(body, 0.6F);
    expect(std::abs(body.position.x - 3.0F) < 0.001F && body.velocity.x == 0.0F,
           "physics resolves a horizontal collision at the collider edge");
    expect(std::abs(body.position.y - 1.8F) < 0.001F,
           "physics preserves the free axis for top-down sliding");
    expect(colliderId == 0 && physics.colliderCount() == 1, "physics world keeps authored static colliders");

    const auto world = nlohmann::json::parse(std::ifstream { std::string { WG_PROJECT_ROOT } + "/data/world/world.json" });
    expect(world.at("tile_size_meters") == 2, "world keeps a two-metre tile scale");
    expect(world.at("regions").size() == 4, "world declares four regions");
    expect(world.at("chunk_size_tiles") == 64, "world uses 64-tile chunk coordinates");
    expect(world.at("assets").at("grass").at("file") == "terrain/grass/grass_base_01.png",
           "runtime defaults to the continuous grass tile family");
    expect(world.at("assets").at("path").at("file") == "terrain/path/path_tile_01.png",
           "runtime defaults to the continuous path tile family");
    for (const auto& terrainAsset : {"grass", "grass_alt", "path"}) {
        const auto& asset = world.at("assets").at(terrainAsset);
        expect(asset.at("anchor") == nlohmann::json::array({8, 80}) && asset.at("scale") == 1.0,
               "top-down terrain compensates imported horizontal transparent padding");
    }
    const auto editorChunk = nlohmann::json::parse(std::ifstream {
        std::string { WG_PROJECT_ROOT } + "/tools/map_editor/data/regions/region_00/chunks/000_000.json" });
    expect(editorChunk.at("ground").at("fill") == "grass", "editor's starter chunk has a terrain fill");

    std::unordered_map<std::string, int> terrainAssetsByCategory;
    std::unordered_map<std::string, int> editorSurfaceTilesByCategory;
    const auto terrainRoot = std::filesystem::path { WG_PROJECT_ROOT } / "assets/terrain";
    for (const auto& entry : std::filesystem::recursive_directory_iterator { terrainRoot }) {
        if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
        const auto metadata = nlohmann::json::parse(std::ifstream { entry.path() });
        if (metadata.value("type", "") != "Tile") continue;
        const auto category = metadata.at("category").get<std::string>();
        const auto file = metadata.at("file").get<std::string>();
        ++terrainAssetsByCategory[category];
        const bool isEditorSurfaceTile = (category == "terrain/grass" && file.starts_with("grass_base_"))
            || (category == "terrain/dirt" && file.starts_with("dirt_base_"))
            || (category == "terrain/path" && file.starts_with("path_tile_"))
            || (category == "terrain/transition" && file.starts_with("grass_dirt_transition_"));
        if (isEditorSurfaceTile) ++editorSurfaceTilesByCategory[category];
    }
    expect(terrainAssetsByCategory["terrain/grass"] >= 20, "terrain metadata contains imported grass tiles");
    expect(terrainAssetsByCategory["terrain/dirt"] >= 7, "terrain metadata contains imported dirt tiles");
    expect(terrainAssetsByCategory["terrain/path"] >= 13, "terrain metadata contains imported path tiles");
    expect(terrainAssetsByCategory["terrain/transition"] >= 16, "terrain metadata contains imported terrain transitions");
    expect(editorSurfaceTilesByCategory["terrain/grass"] >= 20, "editor catalog keeps imported grass surfaces");
    expect(editorSurfaceTilesByCategory["terrain/dirt"] >= 7, "editor catalog keeps imported dirt surfaces");
    expect(editorSurfaceTilesByCategory["terrain/path"] >= 13, "editor catalog keeps imported path surfaces");
    expect(editorSurfaceTilesByCategory["terrain/transition"] >= 10, "editor catalog keeps imported terrain transitions");

    wg::game::scripting::ScriptRuntime scripts;
    expect(scripts.initialize(), "Lua runtime initializes: " + scripts.error());
    expect(scripts.loadFile(std::filesystem::path { WG_PROJECT_ROOT } / "data/scripts/hero_01.lua"),
           "hero Lua script loads: " + scripts.error());
    const auto heroStats = scripts.createCharacterStats("create_hero_01_stats");
    expect(heroStats.has_value(), "hero Lua stats validate: " + scripts.error());
    expect(heroStats && heroStats->hp == 100 && heroStats->mana == 50,
           "Lua script supplies the initial HP and mana");

    auto looping = animation(true);
    Animator animator;
    animator.play(looping);
    animator.update(0.5F);
    expect(animator.currentFrame()->index == 2, "animator advances from elapsed frame time");
    animator.update(0.5F);
    expect(animator.currentFrame()->index == 1, "looping animator returns to first frame");

    animator.play(looping);
    animator.setPlaybackRate(2.0F);
    animator.update(0.25F);
    expect(animator.currentFrame()->index == 2, "animation playback rate supports the run state");

    auto nonLooping = animation(false);
    animator.play(nonLooping);
    animator.update(1.5F);
    expect(animator.currentFrame()->index == 2, "non-looping animator stays at final frame");
    expect(!animator.isPlaying(), "non-looping animator stops at final frame");

    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
