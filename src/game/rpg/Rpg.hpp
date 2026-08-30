#pragma once

#include "engine/physics/PhysicsWorld.hpp"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace wg::game::rpg {

using EntityId = std::uint64_t;
using ContainerId = std::uint64_t;
using ItemInstanceId = std::uint64_t;
using CurrencyId = std::string;
using VocationId = std::string;

enum class Sex { Male, Female };
enum class Attribute { MaximumHp, MaximumMana, Speed, Capacity, Strength, Dexterity, Intelligence, Vitality, Attack, Defense, MagicPower, MagicDefense, Count };
enum class ConditionType { Haste, Slow, Poison, Burning, Regeneration, Stun, Invisibility, Shield, Buff, Debuff, Custom };
enum class ItemType { Generic, Equipment, Consumable, Rune, Container, Currency, Quest };
enum class ContainerType { Inventory, Backpack, Chest, Depot, Bank, Ground, NpcShop, Trade };
enum class EquipmentSlot { Head, Chest, Legs, Feet, Weapon, ShieldOffhand, Accessory, Count };
enum class SpellTarget { Self, Creature, Ground, Area, Direction };
enum class ChatChannel { Local, Say, Whisper, Party, Guild, Private, Trade, Global, System };
enum class PetState { Idle, Follow, Stay, Returning };
enum class MutationOrigin { LocalAuthoritative, ServerAuthoritative, ClientRequest };

constexpr std::size_t attributeCount = static_cast<std::size_t>(Attribute::Count);
constexpr std::size_t equipmentSlotCount = static_cast<std::size_t>(EquipmentSlot::Count);

struct AttributeModifier final {
    std::string source;
    Attribute attribute { Attribute::Strength };
    float flat { 0.0F };
    float multiplier { 0.0F };
};

class Attributes final {
public:
    void setBase(Attribute attribute, float value) noexcept;
    [[nodiscard]] float base(Attribute attribute) const noexcept;
    [[nodiscard]] float effective(Attribute attribute) const noexcept;
    void addModifier(AttributeModifier modifier);
    void removeModifiersFrom(const std::string& source);

private:
    std::array<float, attributeCount> base_ {};
    std::vector<AttributeModifier> modifiers_;
};

struct ResourcePool final {
    float hp { 1.0F };
    float mana { 0.0F };
};

struct Progression final {
    int level { 1 };
    std::int64_t experience { 0 };
    VocationId vocation { "adventurer" };
    Sex sex { Sex::Male };
    std::unordered_set<std::string> unlocks;
};

struct Skill final {
    std::string id;
    int level { 0 };
    std::int64_t experience { 0 };
};

class SkillBook final {
public:
    [[nodiscard]] Skill& ensure(const std::string& id);
    [[nodiscard]] const Skill* find(const std::string& id) const noexcept;
    void addExperience(const std::string& id, std::int64_t amount) noexcept;

private:
    std::unordered_map<std::string, Skill> skills_;
};

struct Condition final {
    std::string id;
    ConditionType type { ConditionType::Custom };
    float remainingSeconds { 0.0F };
    float intensity { 1.0F };
    std::vector<AttributeModifier> modifiers;
};

struct ItemRequirement final {
    int requiredLevel { 0 };
    std::unordered_set<VocationId> allowedVocations;
};

struct ItemDefinition final {
    std::string id;
    ItemType type { ItemType::Generic };
    float weight { 0.0F };
    bool stackable { false };
    int maximumStack { 1 };
    std::int64_t value { 0 };
    int maximumCharges { 0 };
    int maximumDurability { 0 };
    ItemRequirement requirements;
    std::string luaBehavior;
    std::vector<AttributeModifier> attributeModifiers;
};

struct ItemStack final {
    ItemInstanceId instanceId { 0 };
    std::string definitionId;
    int amount { 1 };
    int charges { 0 };
    int durability { 0 };
};

struct Container final {
    ContainerId id { 0 };
    ContainerType type { ContainerType::Inventory };
    std::size_t slots { 0 };
    float maximumWeight { 0.0F };
    std::vector<std::optional<ItemStack>> contents;
};

struct Equipment final {
    std::array<std::optional<ItemStack>, equipmentSlotCount> slots {};
};

struct Outfit final {
    std::string baseOutfit;
    bool addonOne { false };
    bool addonTwo { false };
    std::uint32_t primaryColor { 0xFFFFFFFFU };
    std::uint32_t secondaryColor { 0xFFFFFFFFU };
};

struct Pet final {
    EntityId id { 0 };
    EntityId ownerId { 0 };
    int level { 1 };
    std::int64_t experience { 0 };
    engine::physics::Vector2 position {};
    float followDistance { 72.0F };
    PetState state { PetState::Follow };
    std::string animationState { "idle" };
};

struct Wallet final {
    std::unordered_map<CurrencyId, std::int64_t> balances;
};

class Character final {
public:
    explicit Character(EntityId id = 0) : id_(id) {}

    [[nodiscard]] EntityId id() const noexcept { return id_; }
    [[nodiscard]] Progression& progression() noexcept { return progression_; }
    [[nodiscard]] const Progression& progression() const noexcept { return progression_; }
    [[nodiscard]] Attributes& attributes() noexcept { return attributes_; }
    [[nodiscard]] const Attributes& attributes() const noexcept { return attributes_; }
    [[nodiscard]] ResourcePool& resources() noexcept { return resources_; }
    [[nodiscard]] const ResourcePool& resources() const noexcept { return resources_; }
    [[nodiscard]] SkillBook& skills() noexcept { return skills_; }
    [[nodiscard]] const SkillBook& skills() const noexcept { return skills_; }
    [[nodiscard]] std::vector<Condition>& conditions() noexcept { return conditions_; }
    [[nodiscard]] const std::vector<Condition>& conditions() const noexcept { return conditions_; }
    [[nodiscard]] Equipment& equipment() noexcept { return equipment_; }
    [[nodiscard]] const Equipment& equipment() const noexcept { return equipment_; }
    [[nodiscard]] Outfit& outfit() noexcept { return outfit_; }
    [[nodiscard]] const Outfit& outfit() const noexcept { return outfit_; }
    [[nodiscard]] Wallet& wallet() noexcept { return wallet_; }
    [[nodiscard]] const Wallet& wallet() const noexcept { return wallet_; }
    [[nodiscard]] std::vector<ContainerId>& containers() noexcept { return containers_; }
    [[nodiscard]] std::optional<EntityId>& petId() noexcept { return petId_; }
    void clampResources() noexcept;

private:
    EntityId id_ { 0 };
    Progression progression_;
    Attributes attributes_;
    ResourcePool resources_;
    SkillBook skills_;
    std::vector<Condition> conditions_;
    Equipment equipment_;
    Outfit outfit_;
    Wallet wallet_;
    std::vector<ContainerId> containers_;
    std::optional<EntityId> petId_;
};

struct SpellDefinition final {
    std::string id;
    float manaCost { 0.0F };
    float cooldownSeconds { 0.0F };
    int requiredLevel { 1 };
    std::unordered_set<VocationId> allowedVocations;
    float range { 0.0F };
    SpellTarget target { SpellTarget::Self };
    std::string luaBehavior;
};

struct SpellCastResult final { bool accepted { false }; std::string reason; };

struct ChatMessage final {
    EntityId senderId { 0 };
    std::optional<EntityId> receiverId;
    ChatChannel channel { ChatChannel::Local };
    std::string text;
    double sentAtSeconds { 0.0 };
};

struct ChatPolicy final {
    std::unordered_set<EntityId> mutedSenders;
    std::unordered_set<EntityId> blockedSenders;
    float minimumSecondsBetweenMessages { 0.4F };
    std::size_t maximumTextLength { 240 };
};

class ItemSystem final {
public:
    void registerDefinition(ItemDefinition definition);
    [[nodiscard]] const ItemDefinition* find(const std::string& id) const noexcept;
    [[nodiscard]] bool meetsRequirements(const Character& character, const ItemDefinition& item) const noexcept;
    [[nodiscard]] float weightOf(const ItemStack& stack) const noexcept;

private:
    std::unordered_map<std::string, ItemDefinition> definitions_;
};

class InventorySystem final {
public:
    [[nodiscard]] bool insert(Container& container, ItemStack stack, const ItemSystem& items, std::string& error) const;
    [[nodiscard]] std::optional<ItemStack> remove(Container& container, std::size_t slot, int amount,
                                                  std::string& error) const;
    [[nodiscard]] float weightOf(const Container& container, const ItemSystem& items) const noexcept;
};

class EquipmentSystem final {
public:
    [[nodiscard]] bool equip(Character& character, EquipmentSlot slot, ItemStack item,
                             const ItemSystem& items, std::string& error) const;
    [[nodiscard]] std::optional<ItemStack> unequip(Character& character, EquipmentSlot slot) const;
};

class ConditionSystem final {
public:
    void apply(Character& character, Condition condition) const;
    void tick(Character& character, float deltaSeconds) const;
};

class SpellSystem final {
public:
    void registerDefinition(SpellDefinition definition);
    [[nodiscard]] SpellCastResult cast(Character& caster, const std::string& spellId,
                                       double authoritativeTimeSeconds);

private:
    std::unordered_map<std::string, SpellDefinition> definitions_;
    std::unordered_map<EntityId, std::unordered_map<std::string, double>> cooldowns_;
};

class CombatSystem final {
public:
    [[nodiscard]] float applyDamage(Character& target, float amount) const noexcept;
    [[nodiscard]] float heal(Character& target, float amount) const noexcept;
    [[nodiscard]] bool consumeMana(Character& target, float amount) const noexcept;
};

class EconomySystem final {
public:
    [[nodiscard]] bool add(Wallet& wallet, const CurrencyId& currency, std::int64_t amount) const noexcept;
    [[nodiscard]] bool remove(Wallet& wallet, const CurrencyId& currency, std::int64_t amount) const noexcept;
    [[nodiscard]] bool transfer(Wallet& from, Wallet& to, const CurrencyId& currency, std::int64_t amount) const noexcept;
};

class PetSystem final {
public:
    [[nodiscard]] engine::physics::Vector2 followDirection(const Pet& pet,
                                                            const engine::physics::Vector2& ownerPosition) const noexcept;
};

class ChatSystem final {
public:
    [[nodiscard]] bool accept(const ChatMessage& message, const ChatPolicy& policy, double& lastSentAt,
                              std::string& error) const;
};

class IRpgAuthority {
public:
    virtual ~IRpgAuthority() = default;
    [[nodiscard]] virtual bool permits(MutationOrigin origin, EntityId actorId) const noexcept = 0;
};

class LocalRpgAuthority final : public IRpgAuthority {
public:
    [[nodiscard]] bool permits(MutationOrigin origin, EntityId) const noexcept override
    {
        return origin != MutationOrigin::ClientRequest;
    }
};

struct RpgSystems final {
    ItemSystem items;
    InventorySystem inventory;
    EquipmentSystem equipment;
    ConditionSystem conditions;
    SpellSystem spells;
    CombatSystem combat;
    EconomySystem economy;
    PetSystem pets;
    ChatSystem chat;
    LocalRpgAuthority authority;
};

} // namespace wg::game::rpg
