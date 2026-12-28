#include "action_door_logic.h"

#include "../../../Property.h"
#include <format>
#include "../../../objectManager/ObjectManager.h"
#include "../../../xfiles/x_plus.h"

static const Colour s_LogicColor(200, 200, 0);

action_door_logic::action_door_logic(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
    , m_State(door::CLOSED)
    , m_Logic(true)
{
}

bool action_door_logic::Execute(float DeltaTime)
{
    Object* pObject = m_ObjectAffecter.GetObjectPtr(objectManager);
    if (pObject && pObject->IsKindOf(door::GetRTTI())) {
        door& Door = door::GetSafeType(*pObject);
        Door.SetTargetState(m_State);
        Door.OverRideLogic(m_Logic);
        return true;
    } else {
        // IJB x_DebugMsg("action_door_logic::Execute failed!\n");
    }

    m_bErrorInExecute = true;
    return (!RetryOnError());
}

void action_door_logic::OnEnumProp(prop_enum& rPropList)
{
    //guid specific fields
    m_ObjectAffecter.OnEnumProp(rPropList, "Door");

    rPropList.PropEnumEnum("Target State", "Closed\0Locked\0Open\0", "The target state for the door ", PROP_TYPE_MUST_ENUM);
    rPropList.PropEnumBool("Run Logic", "Let the door run its logic", 0);

    actions_ex_base::OnEnumProp(rPropList);
}

//=============================================================================

bool action_door_logic::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    //guid specific fields
    if (m_ObjectAffecter.OnProperty(rPropQuery, "Door")) {
        return true;
    }

    // The Initial state.
    if (rPropQuery.IsVar("Target State")) {
        if (rPropQuery.IsRead()) {
            switch (m_State) {
            case door::CLOSED:
                rPropQuery.SetVarEnum("Closed");
                break;
            case door::LOCKED:
                rPropQuery.SetVarEnum("Locked");
                break;
            case door::OPEN:
                rPropQuery.SetVarEnum("Open");
                break;
            default:
            {
                assert(false); // IJB ASSERTS( FALSE, "Didn't set the type"  );
            }
            }
        } else {
            if (!x_stricmp("Closed", rPropQuery.GetVarEnum())) {
                m_State = door::CLOSED;
            } else if (!x_stricmp("Locked", rPropQuery.GetVarEnum())) {
                m_State = door::LOCKED;
            } else if (!x_stricmp("Open", rPropQuery.GetVarEnum())) {
                m_State = door::OPEN;
            }
        }

        return true;
    }

    if (rPropQuery.VarBool("Run Logic", m_Logic)) {
        return true;
    }

    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    return false;
}

std::string action_door_logic::GetDescription()
{
    std::string Info;

    Object* pObject = m_ObjectAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        if (pObject->IsKindOf(door::GetRTTI()) == false) {
            //we've got an object but its not a door
            Info = std::string("??? Door Logic on ") + m_ObjectAffecter.GetObjectInfo(objectManager);
        } else {
            switch (m_State) {
            case door::CLOSED:
                Info = "Close Door";
                break;
            case door::LOCKED:
                Info = "Lock Door";
                break;
            case door::OPEN:
                Info = "Open Door";
                break;
            default:
                Info = "Door Logic";
                break;
            }
        }
    } else {
        switch (m_State) {
        case door::CLOSED:
            Info = std::format("Door Close on {}", m_ObjectAffecter.GetObjectInfo(objectManager));
            break;
        case door::LOCKED:
            Info = std::format("Door Lock on {}", m_ObjectAffecter.GetObjectInfo(objectManager));
            break;
        case door::OPEN:
            Info = std::format("Door Open on {}", m_ObjectAffecter.GetObjectInfo(objectManager));
            break;
        default:
            Info = std::format("Door Logic on {}", m_ObjectAffecter.GetObjectInfo(objectManager));
            break;
        }
    }

    return Info;
}
