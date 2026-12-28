#pragma once
#include "trigger_meta_base.h"
#include "../../../GlobalDictionary.h"

class trigger_meta_label : public trigger_meta_base
{
public:
    CREATE_RTTI(trigger_meta_label, trigger_meta_base, actions_ex_base)

    trigger_meta_label(guid ParentGuid, ObjectManager*, ResourceManager*);

    virtual action_ex_types GetType() override { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_META_LABEL; }
    virtual const char*     GetTypeInfo() override { return "Set a META LABEL."; }
    virtual std::string     GetDescription() override;

    virtual bool Execute(float DeltaTime) override;
    virtual void OnEnumProp(prop_enum& rList) override;
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery) override;

    inline std::string GetLabel();

protected:
    int m_Label;
};

inline std::string trigger_meta_label::GetLabel()
{
    if (m_Label != -1) {
        return g_StringMgr.GetString(m_Label);
    } else {
        return "";
    }
}
