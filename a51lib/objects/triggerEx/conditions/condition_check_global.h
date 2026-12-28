#pragma once

#include "../TriggerExConditionals.h"

class condition_check_global : public conditional_ex_base
{
public:
    enum codes
    {
        INVALID_CVAR_CODES = -1,
        CVAR_CODE_EQUAL,
        CVAR_CODE_NOT_EQUAL,
        CVAR_CODE_GREATER_INCLUSIVE,
        CVAR_CODE_LESSER_INCLUSIVE,
        CVAR_CODE_GREATER,
        CVAR_CODE_LESSER,
        CVAR_CODES_END
    };

    condition_check_global(conditional_affecter* pParent);

    virtual conditional_ex_types GetType() { return GetTypeStatic(); }
    static conditional_ex_types  GetTypeStatic() { return TYPE_CONDITION_CHECK_GLOBAL; }
    virtual const char*          GetTypeInfo() { return "Check a globals value."; }
    virtual std::string          GetDescription();

    virtual bool Execute(guid TriggerGuid);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    int GetVariableType();

    static enum_table<codes> m_CodeTableFull;  // Enumeration of the op types..
    static enum_table<codes> m_CodeTableSmall; // Enumeration of the op types..

    int  m_Code;        // Used to determine what type of conditional check to perform
    int  m_GlobalIndex; // Name of the variable
    int  m_VarRaw;      // Raw data of variable is cast into proper type (f32, u32, s32, xbool) at runtime...
    guid m_VarGuid;
};
