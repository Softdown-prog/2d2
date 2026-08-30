#include "game/rpg/Rpg.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace wg::game::rpg {

namespace {

std::size_t attributeIndex(const Attribute attribute) noexcept
{
    return static_cast<std::size_t>(attribute);
}

std::size_t slotIndex(const EquipmentSlot slot) noexcept
{
    return static_cast<std::size_t>(slot);
}

std::string equipmentSource(const EquipmentSlot slot)
{
    return "equipment:" + std::to_string(slotIndex(slot));
}

std::string conditionSource(const std::string& id)
{
    return "condition:" + id;
}

bool vocationAllowed(const VocationId& vocation, const std::unordered_set<VocationId>& allowed) noexcept
{
    return allowed.empty() || allowed.contains(vocation);
}

} // namespace

void Attributes::setBase(const Attribute attribute, const float value) noexcept
{
    base_[attributeIndex(attribute)] = value;
}

float Attributes::base(const Attribute attribute) const noexcept
{
    return base_[attributeIndex(attribute)];
}

float Attributes::effective(const Attribute attribute) const noexcept
{
    float flat = 0.0F;
    float multiplier = 0.0F;
    for (const auto& modifier : modifiers_) {
        if (modifier.attribute != attribute) continue;
        flat += modifier.flat;
        multiplier += modifier.multiplier;
    }
    return std::max(0.0F, (base(attribute) + flat) * (1.0F + multiplier));
}

void Attributes::addModifier(AttributeModifier modifier)
{
    modifiers_.push_back(std::move(modifier));
}

void Attributes::removeModifiersFrom(const std::string& source)
{
    std::erase_if(modifiers_, [&source](const AttributeModifier& modifier) { return modifier.source == source; });
}

Skill& SkillBook::ensure(const std::string& id)
{
    auto [iterator, inserted] = skills_.try_emplace(id, Skill {id});
    return iterator->second;
}

const Skill* SkillBook::find(const std::string& id) const noexcept
{
    const auto iterator = skills_.find(id);
    return iterator == skills_.end() ? nullptr : &iterator->second;
}

void SkillBook::addExperience(const std::string& id, const std::int64_t amount) noexcept
{
    if (amount > 0) ensure(id).experience += amount;
}

void Character::clampResources() noexcept
{
    resources_.hp = std::clamp(resources_.hp, 0.0F, attributes_.effective(Attribute::MaximumHp));
    resources_.mana = std::clamp(resources_.mana, 0.0F, attributes_.effective(Attribute::MaximumMana));
}

void ItemSystem::registerDefinition(ItemDefinition definition)
{
    definitions_.insert_or_assign(definition.id, std::move(definition));
}

const ItemDefinition* ItemSystem::find(const std::string& id) const noexcept
{
    const auto iterator = definitions_.find(id);
    return iterator == definitions_.end() ? nullptr : &iterator->second;
}

bool ItemSystem::meetsRequirements(const Character& character, const ItemDefinition& item) const noexcept
{
    return character.progression().level >= item.requirements.requiredLevel
        && vocationAllowed(character.progression().vocation, item.requirements.allowedVocations);
}

float ItemSystem::weightOf(const ItemStack& stack) const noexcept
{
    const auto* definition = find(stack.definitionId);
    return definition == nullptr ? 0.0F : definition->weight * static_cast<float>(std::max(0, stack.amount));
}

float InventorySystem::weightOf(const Container& container, const ItemSystem& items) const noexcept
{
    float weight = 0.0F;
    for (const auto& item : container.contents) {
        if (item) weight += items.weightOf(*item);
    }
    return weight;
}

bool InventorySystem::insert(Container& container, ItemStack stack, const ItemSystem& items, std::string& error) const
{
    error.clear();
    const auto* definition = items.find(stack.definitionId);
    if (definition == nullptr || stack.amount <= 0) {
        error = "Item stack is invalid";
        return false;
    }
    if (container.maximumWeight > 0.0F
        && weightOf(container, items) + items.weightOf(stack) > container.maximumWeight) {
        error = "Container capacity would be exceeded";
        return false;
    }
    if (container.contents.size() < container.slots) container.contents.resize(container.slots);

    int remaining = stack.amount;
    int availableAmount = 0;
    if (definition->stackable) {
        for (const auto& slot : container.contents) {
            if (slot && slot->definitionId == stack.definitionId && slot->charges == stack.charges
                && slot->durability == stack.durability) {
                availableAmount += std::max(0, definition->maximumStack - slot->amount);
            } else if (!slot) {
                availableAmount += definition->maximumStack;
            }
        }
    } else {
        availableAmount = static_cast<int>(std::count_if(container.contents.begin(), container.contents.end(),
            [](const std::optional<ItemStack>& slot) { return !slot; }));
    }
    if (remaining > availableAmount) {
        error = "Container has no available slot";
        return false;
    }
    if (definition->stackable) {
        for (auto& slot : container.contents) {
            if (!slot || slot->definitionId != stack.definitionId || slot->charges != stack.charges
                || slot->durability != stack.durability || slot->amount >= definition->maximumStack) continue;
            const int moved = std::min(remaining, definition->maximumStack - slot->amount);
            slot->amount += moved;
            remaining -= moved;
            if (remaining == 0) return true;
        }
    }
    for (auto& slot : container.contents) {
        if (slot) continue;
        ItemStack portion = stack;
        portion.amount = definition->stackable ? std::min(remaining, definition->maximumStack) : 1;
        slot = std::move(portion);
        remaining -= slot->amount;
        if (remaining == 0) return true;
    }
    return remaining == 0;
}

std::optional<ItemStack> InventorySystem::remove(Container& container, const std::size_t slot, const int amount,
                                                  std::string& error) const
{
    error.clear();
    if (slot >= container.contents.size() || !container.contents[slot] || amount <= 0
        || amount > container.contents[slot]->amount) {
        error = "Requested item amount is not available";
        return std::nullopt;
    }
    ItemStack result = *container.contents[slot];
    result.amount = amount;
    container.contents[slot]->amount -= amount;
    if (container.contents[slot]->amount == 0) container.contents[slot].reset();
    return result;
}

bool EquipmentSystem::equip(Character& character, const EquipmentSlot slot, ItemStack item,
                            const ItemSystem& items, std::string& error) const
{
    error.clear();
    const auto* definition = items.find(item.definitionId);
    if (definition == nullptr || definition->type != ItemType::Equipment) {
        error = "Item is not equipment";
        return false;
    }
    if (!items.meetsRequirements(character, *definition)) {
        error = "Character does not meet the equipment requirements";
        return false;
    }
    const auto source = equipmentSource(slot);
    character.attributes().removeModifiersFrom(source);
    for (auto modifier : definition->attributeModifiers) {
        modifier.source = source;
        character.attributes().addModifier(std::move(modifier));
    }
    character.equipment().slots[slotIndex(slot)] = std::move(item);
    character.clampResources();
    return true;
}

std::optional<ItemStack> EquipmentSystem::unequip(Character& character, const EquipmentSlot slot) const
{
    auto& equipped = character.equipment().slots[slotIndex(slot)];
    if (!equipped) return std::nullopt;
    auto result = std::move(equipped);
    equipped.reset();
    character.attributes().removeModifiersFrom(equipmentSource(slot));
    character.clampResources();
    return result;
}

void ConditionSystem::apply(Character& character, Condition condition) const
{
    const auto source = conditionSource(condition.id);
    character.attributes().removeModifiersFrom(source);
    for (auto modifier : condition.modifiers) {
        modifier.source = source;
        modifier.flat *= condition.intensity;
        modifier.multiplier *= condition.intensity;
        character.attributes().addModifier(std::move(modifier));
    }
    auto& conditions = character.conditions();
    const auto existing = std::find_if(conditions.begin(), conditions.end(), [&condition](const Condition& current) {
        return current.id == condition.id;
    });
    if (existing != conditions.end()) *existing = std::move(condition);
    else conditions.push_back(std::move(condition));
    character.clampResources();
}

void ConditionSystem::tick(Character& character, const float deltaSeconds) const
{
    if (deltaSeconds <= 0.0F) return;
    auto& conditions = character.conditions();
    for (auto& condition : conditions) condition.remainingSeconds -= deltaSeconds;
    for (const auto& condition : conditions) {
        if (condition.remainingSeconds <= 0.0F) character.attributes().removeModifiersFrom(conditionSource(condition.id));
    }
    std::erase_if(conditions, [](const Condition& condition) { return condition.remainingSeconds <= 0.0F; });
    character.clampResources();
}

void SpellSystem::registerDefinition(SpellDefinition definition)
{
    definitions_.insert_or_assign(definition.id, std::move(definition));
}

SpellCastResult SpellSystem::cast(Character& caster, const std::string& spellId,
                                  const double authoritativeTimeSeconds)
{
    const auto definition = definitions_.find(spellId);
    if (definition == definitions_.end()) return {false, "Unknown spell"};
    const auto& spell = definition->second;
    if (caster.progression().level < spell.requiredLevel
        || !vocationAllowed(caster.progression().vocation, spell.allowedVocations)) {
        return {false, "Caster does not meet spell requirements"};
    }
    if (caster.resources().mana < spell.manaCost) return {false, "Insufficient mana"};
    auto& cooldown = cooldowns_[caster.id()][spell.id];
    if (authoritativeTimeSeconds < cooldown) return {false, "Spell is on cooldown"};
    caster.resources().mana -= spell.manaCost;
    cooldown = authoritativeTimeSeconds + spell.cooldownSeconds;
    return {true, {}};
}

float CombatSystem::applyDamage(Character& target, const float amount) const noexcept
{
    const float applied = std::clamp(amount, 0.0F, target.resources().hp);
    target.resources().hp -= applied;
    return applied;
}

float CombatSystem::heal(Character& target, const float amount) const noexcept
{
    const float maximum = target.attributes().effective(Attribute::MaximumHp);
    const float applied = std::clamp(amount, 0.0F, maximum - target.resources().hp);
    target.resources().hp += applied;
    return applied;
}

bool CombatSystem::consumeMana(Character& target, const float amount) const noexcept
{
    if (amount < 0.0F || target.resources().mana < amount) return false;
    target.resources().mana -= amount;
    return true;
}

bool EconomySystem::add(Wallet& wallet, const CurrencyId& currency, const std::int64_t amount) const noexcept
{
    if (currency.empty() || amount < 0) return false;
    wallet.balances[currency] += amount;
    return true;
}

bool EconomySystem::remove(Wallet& wallet, const CurrencyId& currency, const std::int64_t amount) const noexcept
{
    if (currency.empty() || amount < 0) return false;
    auto& balance = wallet.balances[currency];
    if (balance < amount) return false;
    balance -= amount;
    return true;
}

bool EconomySystem::transfer(Wallet& from, Wallet& to, const CurrencyId& currency, const std::int64_t amount) const noexcept
{
    if (!remove(from, currency, amount)) return false;
    return add(to, currency, amount);
}

engine::physics::Vector2 PetSystem::followDirection(const Pet& pet,
                                                     const engine::physics::Vector2& ownerPosition) const noexcept
{
    const float deltaX = ownerPosition.x - pet.position.x;
    const float deltaY = ownerPosition.y - pet.position.y;
    const float distance = std::sqrt(deltaX * deltaX + deltaY * deltaY);
    if (pet.state != PetState::Follow || distance <= pet.followDistance || distance <= std::numeric_limits<float>::epsilon()) {
        return {};
    }
    return {deltaX / distance, deltaY / distance};
}

bool ChatSystem::accept(const ChatMessage& message, const ChatPolicy& policy, double& lastSentAt,
                        std::string& error) const
{
    error.clear();
    if (message.senderId == 0 || message.text.empty() || message.text.size() > policy.maximumTextLength) {
        error = "Chat message is invalid";
        return false;
    }
    if (policy.mutedSenders.contains(message.senderId) || policy.blockedSenders.contains(message.senderId)) {
        error = "Sender is muted or blocked";
        return false;
    }
    if (message.sentAtSeconds - lastSentAt < policy.minimumSecondsBetweenMessages) {
        error = "Chat rate limit exceeded";
        return false;
    }
    lastSentAt = message.sentAtSeconds;
    return true;
}

} // namespace wg::game::rpg
