#pragma once
#include "../TriggerExActions.h"

class action_load_level : public actions_ex_base
{
public:
    action_load_level(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_LOAD_LEVEL; }
    virtual const char*     GetTypeInfo() { return "Load a new level (GameSide only)"; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    int m_StorageIndex;
};
