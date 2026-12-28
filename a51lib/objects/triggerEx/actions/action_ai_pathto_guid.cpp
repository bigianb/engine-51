#include "action_ai_pathto_guid.h"
#include "../../../characters/Character.h"
#include "../../Group.h"
#include "../../../xfiles/xfs.h"

action_ai_pathto_guid::action_ai_pathto_guid(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : action_ai_base(ParentGuid, om, rm)
    , m_Distance(50.0f)
    , m_YawThreshold(R_180)
    , m_MoveToStyle(loco::MOVE_STYLE_WALK)
    , m_NextAiState(character_state::STATE_IDLE)
    , m_Retreating(false)
    , m_bAlignExact(false)
    , m_bGotoExact(false)
{
}

bool action_ai_pathto_guid::Execute(float DeltaTime)
{
    return action_ai_base::Execute(DeltaTime);
}

void action_ai_pathto_guid::OnEnumProp(prop_enum& rPropList)
{
    action_ai_base::OnEnumProp(rPropList);

    //guid specific fields
    m_LocationAffecter.OnEnumProp(rPropList, "Destination");

    rPropList.PropEnumEnum("Move Style", loco::GetMoveStyleEnum(), "What style of movement to use to get to location.", PROP_TYPE_MUST_ENUM);
    rPropList.PropEnumBool("Retreating", "If this is true, we are trying to get away from the target.", PROP_TYPE_MUST_ENUM);

    rPropList.PropEnumBool("Goto Exact", "If this is true, the character hit the marker's position exactly.", PROP_TYPE_MUST_ENUM);
    if (!m_bGotoExact) {
        rPropList.PropEnumFloat("Distance", "Minimum distance to target pos to consider task complete. (can not be less than 1)", 0);
    }

    rPropList.PropEnumBool("Align Exact", "If this is true, the character will align with the target guid's (hopefully a marker) orientation.", PROP_TYPE_MUST_ENUM);
    if (!m_bAlignExact) {
        rPropList.PropEnumAngle("Yaw Threshold", "Threshold for yaw, if we are more than this much off NPC will turn.", PROP_TYPE_MUST_ENUM);
    }

    if (m_TriggerGuid) {
        rPropList.PropEnumEnum("Next State", character::GetStatesEnum(), "State to transition the AI to after the action is complete.", 0);
    }
}

bool action_ai_pathto_guid::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (action_ai_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.VarBool("Retreating", m_Retreating)) {
        return true;
    }

    if (rPropQuery.VarBool("Must Align", m_bGotoExact)) {
        return true;
    }

    if (rPropQuery.VarBool("Align Exact", m_bAlignExact)) {
        return true;
    }

    if (rPropQuery.VarBool("Goto Exact", m_bGotoExact)) {
        return true;
    }

    if (rPropQuery.VarAngle("Yaw Threshold", m_YawThreshold)) {
        return true;
    }

    if (rPropQuery.IsVar("Move Style")) {
        if (rPropQuery.IsRead()) {
            rPropQuery.SetVarEnum(loco::GetMoveStyleName(m_MoveToStyle));

            return (true);
        } else {
            const char* pString = rPropQuery.GetVarEnum();
            m_MoveToStyle = loco::GetMoveStyleByName(pString);
            return (true);
        }
    }

    if (rPropQuery.IsVar("Next State")) {
        if (rPropQuery.IsRead()) {
            rPropQuery.SetVarEnum(character::GetStateName(m_NextAiState));
            return true;
        } else {
            const char* pString = rPropQuery.GetVarEnum();
            m_NextAiState = character::GetStateByName(pString);
            return true;
        }
    }

    if (rPropQuery.VarFloat("Distance", m_Distance)) {
        if (m_Distance < 1.0f) {
            m_Distance = 1.0f;
        }
        return true;
    }

    //guid specific fields
    if (m_LocationAffecter.OnProperty(rPropQuery, "Destination")) {
        return true;
    }

    return false;
}

std::string action_ai_pathto_guid::GetDescription()
{
    return std::string(xfs("%s %s To %s", GetAIName(), loco::GetMoveStyleName(m_MoveToStyle), m_LocationAffecter.GetObjectInfo(objectManager)));
}

guid action_ai_pathto_guid::GetPathToGuid()
{
    guid Destination = 0;

    Object* pObject = m_LocationAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        Destination = pObject->GetGuid();
    }

    return Destination;
}
