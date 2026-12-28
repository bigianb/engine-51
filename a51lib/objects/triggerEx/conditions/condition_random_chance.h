#pragma once

#include "../TriggerExConditionals.h"

class condition_random_chance : public conditional_ex_base
{
public:
    condition_random_chance(conditional_affecter* pParent);

    virtual conditional_ex_types GetType() { return GetTypeStatic(); }
    static conditional_ex_types  GetTypeStatic() { return TYPE_CONDITION_RANDOM_CHANCE; }
    virtual const char*          GetTypeInfo() { return "Will return TRUE based upon a random chance."; }
    virtual std::string          GetDescription();

    virtual bool Execute(guid TriggerGuid);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    float m_RandomPercent; // Random Chance of a True event...
};
