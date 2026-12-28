#include "action_ai_attack_guid.h"
#include "../../../characters/Character.h"

action_ai_attack_guid::action_ai_attack_guid(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : action_ai_base(ParentGuid, om, rm)
{
}

void action_ai_attack_guid::OnEnumProp(prop_enum& rPropList)
{
    action_ai_base::OnEnumProp(rPropList);

    //guid specific fields
    m_TargetAffecter.OnEnumProp(rPropList, "Target");
}

bool action_ai_attack_guid::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (action_ai_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    //guid specific fields
    if (m_TargetAffecter.OnProperty(rPropQuery, "Target")) {
        return true;
    }

    return false;
}

std::string action_ai_attack_guid::GetDescription()
{
    return std::string(GetAIName()) + " Attack " + m_TargetAffecter.GetObjectInfo(objectManager);
}

guid action_ai_attack_guid::GetTargetGuid()
{
    guid Target = 0;

    Object* pObject = m_TargetAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        Target = pObject->GetGuid();
    }

    return Target;
}
