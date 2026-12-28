#pragma once

#include "../TriggerExConditionals.h"
#include "../affecters/ObjectAffecter.h"

class condition_within_range : public conditional_ex_base
{
public:
    condition_within_range(conditional_affecter* pParent);

    virtual conditional_ex_types GetType() { return GetTypeStatic(); }
    static conditional_ex_types  GetTypeStatic() { return TYPE_CONDITION_WITHIN_RANGE; }
    virtual const char*          GetTypeInfo() { return "Check whether or not an object is within range of another object."; }
    virtual std::string          GetDescription();

    virtual bool Execute(guid TriggerGuid);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    enum check_codes
    {
        INVALID_CHECK_CODES = -1,
        CODE_WITHIN_RANGE,
        CODE_OUT_OF_RANGE,
        CHECK_CODES_END
    };

    int             m_CheckCode; // Used to determine what type of conditional check to perform
    object_affecter m_Affecter1;
    object_affecter m_Affecter2;
    float           m_fDistance;
};
