/*
 * Copyright (C) 2016+ AzerothCore <www.azerothcore.org>, released under GNU AGPL v3 license
 */

#include "Bag.h"
#include "Chat.h"
#include "Config.h"
#include "Item.h"
#include "ObjectMgr.h"
#include "Pet.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "Spell.h"
#include "SpellInfo.h"

namespace
{
    constexpr uint32 SPELL_SUMMON_FELGUARD = 30146;
    constexpr uint32 MOD_SPELL_GLYPH_OF_FELGUARD = 56246;
    constexpr uint32 ITEM_DEFAULT_FELGUARD_WEAPON = 22199;

    bool isEnabled = true;
    bool announceOnLogin = false;
    bool ignoreGlyph = true;
    bool allowOneHanded = false;
    bool avoidRepeat = true;
    bool enableOffhandShield = true;

    struct FelguardEquipState
    {
        uint32 targetWeapon = ITEM_DEFAULT_FELGUARD_WEAPON;
        uint32 targetShield = 0;
        uint32 applyDelayMs = 0;
        uint32 syncTimerMs = 0;
    };

    std::unordered_map<ObjectGuid, FelguardEquipState> playerFelguardState;

    bool CanApplyFelguardTransmog(Player* player)
    {
        return isEnabled && player && (ignoreGlyph || player->HasAura(MOD_SPELL_GLYPH_OF_FELGUARD));
    }

    bool IsOneHandedFelguardWeapon(ItemTemplate const* proto)
    {
        if (!proto || proto->Class != ITEM_CLASS_WEAPON)
            return false;

        switch (proto->SubClass)
        {
            case ITEM_SUBCLASS_WEAPON_AXE:
            case ITEM_SUBCLASS_WEAPON_SWORD:
            case ITEM_SUBCLASS_WEAPON_MACE:
                return true;
            default:
                return false;
        }
    }

    bool IsValidFelguardWeapon(ItemTemplate const* proto)
    {
        if (!proto || proto->Class != ITEM_CLASS_WEAPON)
            return false;

        switch (proto->SubClass)
        {
            case ITEM_SUBCLASS_WEAPON_AXE2:
            case ITEM_SUBCLASS_WEAPON_SWORD2:
            case ITEM_SUBCLASS_WEAPON_POLEARM:
            case ITEM_SUBCLASS_WEAPON_MACE2:
                return true;
            case ITEM_SUBCLASS_WEAPON_AXE:
            case ITEM_SUBCLASS_WEAPON_SWORD:
            case ITEM_SUBCLASS_WEAPON_MACE:
                return allowOneHanded;
            default:
                return false;
        }
    }

    bool IsValidFelguardShield(ItemTemplate const* proto)
    {
        if (!proto)
            return false;

        return proto->InventoryType == INVTYPE_SHIELD ||
               (proto->Class == ITEM_CLASS_ARMOR && proto->SubClass == ITEM_SUBCLASS_ARMOR_SHIELD);
    }

    void CollectBagPool(Player* player, std::vector<uint32>& weaponPool, std::vector<uint32>& shieldPool)
    {
        std::set<uint32> uniqueWeapons;
        std::set<uint32> uniqueShields;

        auto checkItem = [&](Item* item)
        {
            if (!item)
                return;

            ItemTemplate const* proto = item->GetTemplate();
            if (IsValidFelguardWeapon(proto))
                uniqueWeapons.insert(proto->ItemId);
            else if (enableOffhandShield && IsValidFelguardShield(proto))
                uniqueShields.insert(proto->ItemId);
        };

        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            checkItem(player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot));

        for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
        {
            if (Bag* pBag = player->GetBagByPos(bag))
            {
                for (uint32 slot = 0; slot < pBag->GetBagSize(); ++slot)
                    checkItem(pBag->GetItemByPos(slot));
            }
        }

        weaponPool.assign(uniqueWeapons.begin(), uniqueWeapons.end());
        shieldPool.assign(uniqueShields.begin(), uniqueShields.end());
    }
    bool HasItemInBags(Player* player, uint32 itemId)
    {
        if (itemId == 0)
            return false;

        for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
            if (Item* item = player->GetItemByPos(INVENTORY_SLOT_BAG_0, slot); item && item->GetEntry() == itemId)
                return true;

        for (uint8 bag = INVENTORY_SLOT_BAG_START; bag < INVENTORY_SLOT_BAG_END; ++bag)
        {
            if (Bag* pBag = player->GetBagByPos(bag))
            {
                for (uint32 slot = 0; slot < pBag->GetBagSize(); ++slot)
                    if (Item* item = pBag->GetItemByPos(slot); item && item->GetEntry() == itemId)
                        return true;
            }
        }

        return false;
    }

    void RollNextFelguardEquipment(Player* player)
    {
        if (!isEnabled || !player)
            return;

        FelguardEquipState& state = playerFelguardState[player->GetGUID()];
        state.applyDelayMs = 250;

        if (!CanApplyFelguardTransmog(player))
        {
            state.targetWeapon = ITEM_DEFAULT_FELGUARD_WEAPON;
            state.targetShield = 0;
            return;
        }

        std::vector<uint32> weaponPool;
        std::vector<uint32> shieldPool;
        CollectBagPool(player, weaponPool, shieldPool);

        if (!weaponPool.empty())
        {
            if (avoidRepeat && weaponPool.size() > 1)
                std::erase(weaponPool, state.targetWeapon);

            state.targetWeapon = Acore::Containers::SelectRandomContainerElement(weaponPool);
        }
        else
            state.targetWeapon = ITEM_DEFAULT_FELGUARD_WEAPON;

        // 仅当抽中的主手武器为单手武器时，才搭配副手盾牌
        ItemTemplate const* chosenProto = sObjectMgr->GetItemTemplate(state.targetWeapon);
        bool canEquipShield = enableOffhandShield && IsOneHandedFelguardWeapon(chosenProto) && !shieldPool.empty();

        if (canEquipShield)
        {
            if (avoidRepeat && shieldPool.size() > 1)
                std::erase(shieldPool, state.targetShield);

            state.targetShield = Acore::Containers::SelectRandomContainerElement(shieldPool);
        }
        else
            state.targetShield = 0;
    }
}

class RetailFelguardGlyphWorldScript : public WorldScript
{
public:
    RetailFelguardGlyphWorldScript() : WorldScript("RetailFelguardGlyphWorldScript", {
        WORLDHOOK_ON_BEFORE_CONFIG_LOAD
    }) {}

    void OnBeforeConfigLoad(bool /*reload*/) override
    {
        isEnabled = sConfigMgr->GetOption<bool>("RetailFelguardGlyph.Enable", true);
        announceOnLogin = sConfigMgr->GetOption<bool>("RetailFelguardGlyph.Announce", false);
        ignoreGlyph = sConfigMgr->GetOption<bool>("RetailFelguardGlyph.IgnoreGlyph", true);
        allowOneHanded = sConfigMgr->GetOption<bool>("RetailFelguardGlyph.AllowOneHanded", false);
        avoidRepeat = sConfigMgr->GetOption<bool>("RetailFelguardGlyph.AvoidRepeat", true);
        enableOffhandShield = sConfigMgr->GetOption<bool>("RetailFelguardGlyph.OffhandShield.Enable", true);
    }
};

class RetailFelguardGlyphSpellSC : public SpellSC
{
public:
    RetailFelguardGlyphSpellSC() : SpellSC("RetailFelguardGlyphSpellSC") {}

    void OnSpellCast(Spell* /*spell*/, Unit* caster, SpellInfo const* spellInfo, bool /*skipCheck*/) override
    {
        if (isEnabled && caster && spellInfo && spellInfo->Id == SPELL_SUMMON_FELGUARD)
            if (Player* player = caster->ToPlayer())
                RollNextFelguardEquipment(player);
    }
};

class RetailFelguardGlyphPlayerScript : public PlayerScript
{
public:
    RetailFelguardGlyphPlayerScript() : PlayerScript("RetailFelguardGlyphPlayerScript", {
        PLAYERHOOK_ON_LOGIN,
        PLAYERHOOK_ON_LOGOUT,
        PLAYERHOOK_ON_UPDATE
    }) {}

    void OnPlayerLogin(Player* player) override
    {
        if (isEnabled && announceOnLogin)
            ChatHandler(player->GetSession()).SendSysMessage("This server is running |cff4CFF00mod-retail-felguard-glyph|r.");

        RollNextFelguardEquipment(player);
    }

    void OnPlayerLogout(Player* player) override
    {
        playerFelguardState.erase(player->GetGUID());
    }

    void OnPlayerUpdate(Player* player, uint32 diff) override
    {
        if (!isEnabled)
            return;

        auto it = playerFelguardState.find(player->GetGUID());
        if (it == playerFelguardState.end())
            return;

        FelguardEquipState& state = it->second;
        Pet* pet = player->GetPet();
        if (!pet || pet->GetUInt32Value(UNIT_CREATED_BY_SPELL) != SPELL_SUMMON_FELGUARD)
            return;

        if (state.applyDelayMs > 0)
        {
            if (diff >= state.applyDelayMs)
            {
                state.applyDelayMs = 0;
                pet->SetVirtualItem(0, state.targetWeapon);
                pet->SetVirtualItem(1, state.targetShield);
            }
            else
                state.applyDelayMs -= diff;
            return;
        }

        state.syncTimerMs += diff;
        if (state.syncTimerMs < 1000)
            return;
        state.syncTimerMs = 0;

        if (state.targetWeapon != ITEM_DEFAULT_FELGUARD_WEAPON && !HasItemInBags(player, state.targetWeapon))
        {
            state.targetWeapon = ITEM_DEFAULT_FELGUARD_WEAPON;
            state.targetShield = 0; // 主手武器被移出并恢复默认双手斧时，同步卸下副手盾牌
        }

        if (state.targetShield != 0 && (!enableOffhandShield || !HasItemInBags(player, state.targetShield)))
            state.targetShield = 0;

        if (pet->GetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID) != state.targetWeapon)
            pet->SetVirtualItem(0, state.targetWeapon);

        if (pet->GetUInt32Value(UNIT_VIRTUAL_ITEM_SLOT_ID + 1) != state.targetShield)
            pet->SetVirtualItem(1, state.targetShield);
    }
};

void Addmod_retail_felguard_glyphScripts()
{
    new RetailFelguardGlyphWorldScript();
    new RetailFelguardGlyphSpellSC();
    new RetailFelguardGlyphPlayerScript();
}
