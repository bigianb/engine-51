#pragma once

#include "../TriggerExActions.h"
#include "../affecters/ObjectAffecter.h"
#include "../../Door.h"

class action_door_logic : public actions_ex_base
{
public:
    action_door_logic(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_DOOR_LOGIC; }
    virtual const char*     GetTypeInfo() { return "Affect a Door."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    object_affecter m_ObjectAffecter;
    door::state     m_State;
    bool            m_Logic;
};
