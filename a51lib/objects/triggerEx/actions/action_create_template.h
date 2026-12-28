#pragma once

#include "../TriggerExActions.h"

class action_create_template : public actions_ex_base
{
public:
    action_create_template(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_CREATE_TEMPLATE; }
    virtual const char*     GetTypeInfo() { return "Create an object from a template."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    bool AddGuidToGroup(const guid& Guid);

protected:
    int m_StorageIndex;
    int m_TemplateIndex;

    guid m_Marker; //Position
    guid m_Group;
};
