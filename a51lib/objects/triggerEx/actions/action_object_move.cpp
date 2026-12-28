
#include "action_object_move.h"
#include "../../../objectManager/ObjectManager.h"
#include "../../../characters/Character.h"
#include "../../Player.h"
#include "../../../xfiles/xfs.h"

static const Colour s_MoveColor             (255,0,255);

action_object_move::action_object_move ( guid ParentGuid, ObjectManager* om, ResourceManager* rm ) : actions_ex_base( ParentGuid, om, rm ),
m_bAlignToMarker(true)
{
}

//=============================================================================

bool action_object_move::Execute ( float DeltaTime )
{
    if ( m_Marker != 0 )
    {
        Object *pMarker = objectManager->GetObjectByGuid(m_Marker);
        Object* pObject = m_ObjectAffecter.GetObjectPtr(objectManager);
        if (pMarker && pObject)
        {
            Matrix4 M;
            if (m_bAlignToMarker)
            {
                // Moving an NPC?
                if( pObject->IsKindOf( character::GetRTTI() ) )
                {
                    // To align with the marker, we need to adjust the Yaw by 180 -> See actor::OnTransform()
                    Radian3 AdjustedRotation = pMarker->GetL2W().GetRotation();
                    AdjustedRotation.yaw += R_180;
                    M.Setup( Vector3(1.0f,1.0f,1.0f), AdjustedRotation, pMarker->GetPosition() );
                }
                else
                {
                    M.Setup( Vector3(1.0f,1.0f,1.0f), pMarker->GetL2W().GetRotation(), pMarker->GetPosition() );
                }
            }
            else
            {
                M.Setup( Vector3(1.0f,1.0f,1.0f), pObject->GetL2W().GetRotation(), pMarker->GetPosition() );
            }

            // Update polycache around the object
            g_PolyCache.InvalidateCells( pObject->GetBBox(), pObject->GetGuid() );

            //some objects require zones set first, some after, doing both to be safe
            pObject->SetZone1( pMarker->GetZone1() );
            pObject->SetZone2( pMarker->GetZone2() );   
            pObject->OnTriggerTransform( M );
            pObject->SetZone1( pMarker->GetZone1() );
            pObject->SetZone2( pMarker->GetZone2() );

            if( pObject->IsKindOf( player::GetRTTI() ) )
            {
                ((player*)pObject)->Teleport( pObject->GetPosition(), false, false );
            }
            else if( pObject->IsKindOf( actor::GetRTTI() ) )
            {
                actor* pActor = (actor*)pObject;
                pActor->InitZoneTracking();
            }

            // Update polycache around the object
            g_PolyCache.InvalidateCells( pObject->GetBBox(), pObject->GetGuid() );

            return true;
        }
    }

    m_bErrorInExecute = true;
    return (!RetryOnError());
}


void action_object_move::OnEnumProp	( prop_enum& rPropList )
{
    //guid specific fields
    m_ObjectAffecter.OnEnumProp( rPropList, "Object" );

    rPropList.PropEnumGuid(  "Marker" ,       "Use a marker to move this object; gets position, rotation, and zone.", 0 );
    rPropList.PropEnumBool(  "AlignToMarker" ,"If true the markers rotation is used to rotate the moved object.", 0 );

    actions_ex_base::OnEnumProp( rPropList );
}

bool action_object_move::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if( m_ObjectAffecter.OnProperty( rPropQuery, "Object" ) )
        return true;

    if ( rPropQuery.VarGUID ( "Marker", m_Marker ) )
        return true;

    if ( rPropQuery.VarBool ( "AlignToMarker", m_bAlignToMarker ) )
        return true;

    if( actions_ex_base::OnProperty(objectManager, rPropQuery) )
        return true;
  
    return false;
}

std::string action_object_move::GetDescription(  )
{
    std::string info;
    if ( m_Marker == 0 )
    {
        info = xfs("Move %s Where?", m_ObjectAffecter.GetObjectInfo(objectManager));          
    }
    else
    {
        info = xfs("Move %s", m_ObjectAffecter.GetObjectInfo(objectManager));          
    }
    return info;
}


