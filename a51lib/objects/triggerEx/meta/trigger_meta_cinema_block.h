#pragma once
#include "trigger_meta_base.h"

class trigger_meta_cinema_block : public trigger_meta_base
{
public:
    CREATE_RTTI(trigger_meta_cinema_block, trigger_meta_base, actions_ex_base)

    trigger_meta_cinema_block(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() override { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_META_CINEMA_BLOCK; }
    virtual const char*     GetTypeInfo() override { return "Set a META CINEMA BLOCK."; }
    virtual std::string     GetDescription() override;

    virtual bool Execute(float DeltaTime) override;
    virtual void OnEnumProp(prop_enum& rList) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery) override;

protected:
    guid m_CinemaGUID;
    char m_BlockingMarker[256];
};
