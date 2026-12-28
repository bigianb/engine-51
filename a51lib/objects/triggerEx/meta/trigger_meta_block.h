#pragma once

#include "trigger_meta_base.h"
#include "../affecters/ConditionalAffecter.h"

class trigger_meta_block : public trigger_meta_base
{
public:
    CREATE_RTTI(trigger_meta_block, trigger_meta_base, actions_ex_base)

    trigger_meta_block(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() override { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_META_BLOCK; }
    virtual const char*     GetTypeInfo() override { return "Set a META BLOCK (with possible condition)."; }
    virtual std::string     GetDescription() override;

    virtual bool Execute(float DeltaTime) override;
    virtual void OnEnumProp(prop_enum& rList) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery) override;

protected:
    conditional_affecter m_ConditionAffecter;
};
