#include "action_object_destroy.h"
#include "../../../Colour.h"
#include "../../../objectManager/ObjectManager.h"
#include "../TriggerExObject.h"

static const Colour s_DestroyColor(255, 255, 255);

action_object_destroy::action_object_destroy(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
{
}

bool action_object_destroy::Execute(float DeltaTime)
{
    Object* pObject = m_ObjectAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        if (pObject->GetGuid() == m_TriggerGuid) {
            trigger_ex_object* pTrigger = (trigger_ex_object*)pObject;
            pTrigger->KillTrigger();
            //return false so execution stops
            return false;
        }

        objectManager->DestroyObject(pObject->GetGuid());
    }

    return true;
}

void action_object_destroy::OnEnumProp(prop_enum& rPropList)
{
    //guid specific fields
    m_ObjectAffecter.OnEnumProp(rPropList, "Object");

    actions_ex_base::OnEnumProp(rPropList);
}

bool action_object_destroy::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if (m_ObjectAffecter.OnProperty(rPropQuery, "Object")) {
        return true;
    }

    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    return false;
}

std::string action_object_destroy::GetDescription()
{
    return std::string("Destroy ") + m_ObjectAffecter.GetObjectInfo(objectManager);
}
