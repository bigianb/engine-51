#pragma once

#include "../TriggerExActions.h"
#include "../affecters/ObjectAffecter.h"

class action_object_activation : public actions_ex_base
{
public:
    action_object_activation(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() override { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_OBJECT_ACTIVATION; }
    virtual const char*     GetTypeInfo() override { return "Activate or Deactivate an object."; }
    virtual std::string     GetDescription() override;

    virtual bool Execute(float DeltaTime) override;
    virtual void OnEnumProp(prop_enum& rList) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery) override;

protected:
    enum activate_codes
    {
        INVALID_ACTIVATE_CODES = -1,
        CODE_ACTIVATE,
        CODE_DEACTIVATE,
        ACTIVATE_CODES_END
    };

    int             m_ActivateCode;
    object_affecter m_ObjectAffecter;
};
