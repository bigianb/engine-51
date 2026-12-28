
#include "action_ai_lookat_guid.h"
#include "../../../characters/Character.h"

action_ai_lookat_guid::action_ai_lookat_guid(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : action_ai_base(ParentGuid, om, rm)
    , m_HeadLookat(false)
    , m_SightDistance(3000.0f)
    , m_SightFOV(45.0f)
    , m_NextAiState(character_state::STATE_IDLE)
{
}

void action_ai_lookat_guid::OnEnumProp(prop_enum& rPropList)
{
    action_ai_base::OnEnumProp(rPropList);

    //guid specific fields
    m_TargetAffecter.OnEnumProp(rPropList, "LookAt");

    rPropList.PropEnumBool("HeadLookat", "If true this sets what we lookat with our head (won't play turn anims to look at it)", 0);
    rPropList.PropEnumFloat("SightDist", "Sight distance that target must be within", 0);
    rPropList.PropEnumFloat("SightFOV", "Sight FOV that target must be within", 0);

    if (m_TriggerGuid) {
        rPropList.PropEnumEnum("Next State", character::GetStatesEnum(), "State to transition the AI to after the action is complete.", 0);
    }
}

//=============================================================================

bool action_ai_lookat_guid::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (action_ai_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.IsVar("Next State")) {
        if (rPropQuery.IsRead()) {
            rPropQuery.SetVarEnum(character::GetStateName(m_NextAiState));
            return true;
        } else {
            const char* pString = rPropQuery.GetVarEnum();
            m_NextAiState = (int)character::GetStateByName(pString);
            return true;
        }
    }

    if (rPropQuery.VarBool("HeadLookat", m_HeadLookat)) {
        return true;
    }

    if (rPropQuery.VarFloat("SightDist", m_SightDistance)) {
        return true;
    }

    if (rPropQuery.VarFloat("SightFOV", m_SightFOV)) {
        return true;
    }

    //guid specific fields
    if (m_TargetAffecter.OnProperty(rPropQuery, "LookAt")) {
        return true;
    }

    return false;
}

std::string action_ai_lookat_guid::GetDescription()
{
    std::string Info;

    // Guid specified?
    if (m_TargetAffecter.GetGuid() != 0) {
        std::string objectName(m_TargetAffecter.GetObjectInfo(objectManager));
        if (m_HeadLookat) {
            Info = std::string(GetAIName()) + " Head Look at " + objectName;
        } else {
            Info = std::string(GetAIName()) + " Look at " + objectName;
        }
    } else {
        if (m_HeadLookat) {
            Info = std::string(GetAIName()) + " Clear Head look at ";
        } else {
            Info = std::string(GetAIName()) + " Clear look at ";
        }
    }

    return Info;
}

guid action_ai_lookat_guid::GetLookAtGuid()
{
    guid LookAt = 0;

    Object* pObject = m_TargetAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        LookAt = pObject->GetGuid();
    }

    return LookAt;
}
