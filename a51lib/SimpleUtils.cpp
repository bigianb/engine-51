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

BBox SMP_UTIL_GetUntransformedBBox( const Matrix4& M, const BBox& TransBBox )
{
    Matrix4 InverseM(M);

    InverseM.InvertSRT();

    BBox UnTransformedBBox = TransBBox;

    UnTransformedBBox.Transform( InverseM );

    return UnTransformedBBox;
}


void SMP_UTIL_PointObjectAt( 
                                 Object*            pObject, 
                                 const Vector3&     rDir, 
                                 const Vector3&     rPos, 
                                 const float          Roll )
{
    assert( pObject != nullptr );
    
    Radian  Pitch,Yaw;
    Matrix4 M;
    
    rDir.GetPitchYaw( Pitch,Yaw );
    
    M.Setup( Vector3(1.0f,1.0f,1.0f), Radian3(Pitch,Yaw,Roll), rPos );
    
    pObject->OnTransform( M );
}
