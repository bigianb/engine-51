#include "condition_player_has_item.h"
#include "../../../GlobalDictionary.h"
#include "../affecters/ConditionalAffecter.h"
#include "../../Object.h"
#include "../../Player.h"
#include "../../../objectManager/ObjectManager.h"
#include "../../../SimpleUtils.h"
#include "../../../xfiles/x_plus.h"

condition_player_has_item::condition_player_has_item(conditional_affecter* pParent)
    : conditional_ex_base(pParent)
    , m_Code(ITEM_CODE_HAS_ITEM)
    , m_Item(INVEN_NULL)
{
}

bool condition_player_has_item::Execute(guid TriggerGuid)
{
    (void)TriggerGuid;

    player* pPlayer = SMP_UTIL_GetActivePlayer(m_pParent->objectManager);

    if (pPlayer == nullptr) {
        return false;
    }

    bool bHasItem = true;

    bHasItem = pPlayer->GetInventory2().HasItem(m_Item);

    switch (m_Code) {
    case ITEM_CODE_HAS_ITEM:
        if (bHasItem) {
            return true;
        }
        break;
    case ITEM_CODE_NOT_HAVE_ITEM:
        if (!bHasItem) {
            return true;
        }
        break;
    default:
        assert(0);
        break;
    }

    return false;
}

void condition_player_has_item::OnEnumProp(prop_enum& rPropList)
{
    rPropList.PropEnumInt("Code", "", PROP_TYPE_DONT_SHOW);
    rPropList.PropEnumEnum("Item", inventory2::GetEnumString().c_str(), "Item to check.", PROP_TYPE_MUST_ENUM);

    rPropList.PropEnumEnum("Operation", "Has Item\0Does NOT have item\0", "Logic available to this condtional.", PROP_TYPE_DONT_SAVE);

    conditional_ex_base::OnEnumProp(rPropList);
}

bool condition_player_has_item::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (rPropQuery.VarInt("Code", m_Code)) {
        return true;
    }

    if (rPropQuery.IsVar("Item")) {
        if (rPropQuery.IsRead()) {
            rPropQuery.SetVarEnum(inventory2::ItemToName(m_Item));
        } else {
            m_Item = inventory2::NameToItem(rPropQuery.GetVarEnum());
        }
        return true;
    }

    if (rPropQuery.IsVar("Operation")) {
        if (rPropQuery.IsRead()) {
            switch (m_Code) {
            case ITEM_CODE_HAS_ITEM:
                rPropQuery.SetVarEnum("Has Item");
                break;
            case ITEM_CODE_NOT_HAVE_ITEM:
                rPropQuery.SetVarEnum("Does NOT have item");
                break;
            default:
                assert(false);
                break;
            }

            return (true);
        } else {
            const char* pString = rPropQuery.GetVarEnum();

            if (x_stricmp(pString, "Has Item") == 0) { m_Code = ITEM_CODE_HAS_ITEM; }
            if (x_stricmp(pString, "Does NOT have item") == 0) { m_Code = ITEM_CODE_NOT_HAVE_ITEM; }

            return (true);
        }
    }

    if (conditional_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    return false;
}

std::string condition_player_has_item::GetDescription()
{
    std::string Info;
    switch (m_Code) {
    case ITEM_CODE_HAS_ITEM:
        Info = std::string("Player has ") + inventory2::ItemToName(m_Item);
        break;
    case ITEM_CODE_NOT_HAVE_ITEM:
        Info = std::string("Player does not have ") + inventory2::ItemToName(m_Item);
        break;
    default:
        assert(0);
        break;
    }
    return Info;
}
