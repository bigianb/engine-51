#pragma once
#include "trigger_meta_base.h"

class trigger_meta_delay : public trigger_meta_base
{
public:
    CREATE_RTTI(trigger_meta_delay, trigger_meta_base, actions_ex_base)

    trigger_meta_delay(guid ParentGuid, ObjectManager*, ResourceManager*);

    virtual action_ex_types GetType() override { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_META_DELAY; }
    virtual const char*     GetTypeInfo() override { return "Set a META DELAY."; }
    virtual std::string     GetDescription() override;

    virtual bool Execute(float DeltaTime) override;
    virtual void OnEnumProp(prop_enum& rList) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery) override;
    virtual void OnActivate(bool Flag) override;

protected:
    float m_DelayTime;
    float m_TimeDelayingSoFar;
};
