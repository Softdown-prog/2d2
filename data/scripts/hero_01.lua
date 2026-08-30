-- Rules data belongs to Lua. C++ loads and validates this table but does not
-- yet apply damage, consume mana or resolve combat in this milestone.
function create_hero_01_stats()
    return {
        maximum_hp = 100,
        hp = 100,
        maximum_mana = 50,
        mana = 50,
        attack = 12,
        defense = 8,
        magic_power = 10,
        magic_defense = 6
    }
end
