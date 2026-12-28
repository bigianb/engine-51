#pragma once
#include "action_ai_base.h"

class action_ai_attack_guid : public action_ai_base
{
public:
    action_ai_attack_guid(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AI_ATTACK_GUID; }
    virtual const char*     GetTypeInfo() { return "Attack a particular guid."; }
    virtual std::string     GetDescription();

    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

    virtual ai_action_types GetAIActionType() { return AI_ATTACK_GUID; }

    guid GetTargetGuid();

protected:
    object_affecter m_TargetAffecter;
};
