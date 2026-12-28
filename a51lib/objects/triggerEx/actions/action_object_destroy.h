#pragma once

#include "../TriggerExActions.h"
#include "../affecters/ObjectAffecter.h"

class action_object_destroy : public actions_ex_base
{
public:
    action_object_destroy(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_DESTORY_OBJECT; }
    virtual const char*     GetTypeInfo() { return "Destroy an object."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    object_affecter m_ObjectAffecter;
};
