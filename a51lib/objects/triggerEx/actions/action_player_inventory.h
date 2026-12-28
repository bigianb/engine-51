#pragma once

#include "../TriggerExActions.h"
#include "../../../inventory/Inventory.h"

class action_player_inventory : public actions_ex_base
{
public:
    action_player_inventory(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_PLAYER_INVENTORY; }
    virtual const char*     GetTypeInfo() { return "Give item to player, or take item from player."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    enum codes
    {
        INVALID_PLAYER_ITEM_CODES = -1,
        PLAYER_ITEM_CODE_GIVE,
        PLAYER_ITEM_CODE_TAKE,
        PLAYER_ITEM_CODES_END
    };

    int        m_Code; // Used to determine what type of action to perform
    inven_item m_Item; // ID of item to see if player has
    bool       m_RemoveAllItem;
};
