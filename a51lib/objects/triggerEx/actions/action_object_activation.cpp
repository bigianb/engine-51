#include "action_object_activation.h"
#include "../../../Colour.h"
#include "../../../xfiles/x_plus.h"
#include "../../../zoneManager/ZoneManager.h"

static const Colour s_ActivateColor(0, 255, 0);
static const Colour s_DeactivateColor(255, 0, 0);

action_object_activation::action_object_activation(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
    , m_ActivateCode(CODE_ACTIVATE)
{
}

bool action_object_activation::Execute(float DeltaTime)
{
    Object* pObject = m_ObjectAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        switch (m_ActivateCode) {
        case CODE_ACTIVATE:
            if (pObject->GetType() == Object::TYPE_ZONE_PORTAL) {
                g_ZoneMgr.TurnPortalOn(pObject->GetGuid());
            } else {
                pObject->OnActivate(true);
            }
            break;
        case CODE_DEACTIVATE:
            if (pObject->GetType() == Object::TYPE_ZONE_PORTAL) {
                g_ZoneMgr.TurnPortalOff(pObject->GetGuid());
            } else {
                pObject->OnActivate(false);
            }
            break;
        default:
            assert(0);
            break;
        }
    }

    return true;
}

void action_object_activation::OnEnumProp(prop_enum& rPropList)
{
    //guid specific fields
    m_ObjectAffecter.OnEnumProp(rPropList, "Object");

    rPropList.PropEnumInt("ActivateCode", "", PROP_TYPE_DONT_SHOW);
    rPropList.PropEnumEnum("Operation", "Activate\0Deactivate\0", "Shall we activate or deactivate this object.", PROP_TYPE_DONT_SAVE | PROP_TYPE_MUST_ENUM);

    actions_ex_base::OnEnumProp(rPropList);
}

bool action_object_activation::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if (m_ObjectAffecter.OnProperty(rPropQuery, "Object")) {
        return true;
    }

    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.VarInt("ActivateCode", m_ActivateCode)) {
        return true;
    }

    if (rPropQuery.IsVar("Operation")) {

        if (rPropQuery.IsRead()) {
            switch (m_ActivateCode) {
            case CODE_ACTIVATE:
                rPropQuery.SetVarEnum("Activate");
                break;
            case CODE_DEACTIVATE:
                rPropQuery.SetVarEnum("Deactivate");
                break;
            default:
                assert(0);
                break;
            }

            return true;
        } else {
            const char* pString = rPropQuery.GetVarEnum();
            if (x_stricmp(pString, "Activate") == 0) { m_ActivateCode = CODE_ACTIVATE; }
            if (x_stricmp(pString, "Deactivate") == 0) { m_ActivateCode = CODE_DEACTIVATE; }

            return (true);
        }
    }

    return false;
}

std::string action_object_activation::GetDescription()
{
    std::string Info;

    switch (m_ActivateCode) {
    case CODE_ACTIVATE:
        Info = std::string("Activate ") + m_ObjectAffecter.GetObjectInfo(objectManager);
        break;
    case CODE_DEACTIVATE:
        Info = std::string("Deactivate ") + m_ObjectAffecter.GetObjectInfo(objectManager);
        break;
    default:
        assert(0);
        break;
    }

    return Info;
}
