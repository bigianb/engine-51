#include "SimpleUtils.h"
#include "objects/Player.h"

class God;
God* SMP_UTIL_Get_God(ObjectManager* om)
{
    slot_id GodSlot = om->GetFirst(Object::TYPE_GOD);
    God*    pGod = nullptr;

    if (GodSlot != SLOT_NULL) {
        Object* pObject = om->GetObjectBySlot(GodSlot);
        if (pObject) {
            pGod = (God*)pObject;
        } else {
            pGod = nullptr;
        }
    }

    return pGod;
}

player* SMP_UTIL_GetActivePlayer(ObjectManager* om)
{
    slot_id PlayerSlot = om->GetFirst(Object::TYPE_PLAYER);

    while (PlayerSlot != SLOT_NULL) {
        player* pPlayer = (player*)om->GetObjectBySlot(PlayerSlot);
        if (pPlayer && pPlayer->IsActivePlayer()) {
            return pPlayer;
        }
        PlayerSlot = om->GetNext(PlayerSlot);
    }

    return nullptr;
}
