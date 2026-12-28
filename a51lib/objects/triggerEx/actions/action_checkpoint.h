#pragma once

#include "../TriggerExActions.h"

class action_checkpoint : public actions_ex_base
{
public:
    action_checkpoint(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_CHECKPOINT; }
    virtual const char*     GetTypeInfo() { return "Save a checkpoint."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    int  m_CPTableName;
    int  m_CPTitleName;
    guid m_TriggerGuidRestore;
    guid m_TriggerGuidDebugSkip;
};
