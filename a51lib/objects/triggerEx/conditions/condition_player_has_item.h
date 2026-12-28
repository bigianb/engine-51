#pragma once

#include "../TriggerExConditionals.h"
#include "../../../inventory/Inventory.h"

class condition_player_has_item : public conditional_ex_base
{
public:
    condition_player_has_item(conditional_affecter* pParent);

    virtual conditional_ex_types GetType() { return GetTypeStatic(); }
    static conditional_ex_types  GetTypeStatic() { return TYPE_CONDITION_PLAYER_HAS; }
    virtual const char*          GetTypeInfo() { return "Check if the player has a particular item."; }
    virtual std::string          GetDescription();

    virtual bool Execute(guid TriggerGuid);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    enum codes
    {
        INVALID_ITEM_CODES = -1,
        ITEM_CODE_HAS_ITEM,
        ITEM_CODE_NOT_HAVE_ITEM,
        ITEM_CODES_END
    };

    int        m_Code; // Used to determine what type of conditional check to perform
    inven_item m_Item; // ID of item to see if player has
};
