#pragma once
#include "../TriggerExActions.h"


class action_affect_global : public actions_ex_base
{
public:
    action_affect_global(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AFFECT_GLOBAL_VAR; }
    virtual const char*     GetTypeInfo() { return "Alter a Global Variable."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);
    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

protected:
    int GetVariableType();

    enum variable_codes
    {
        INVALID_VAR_CODES = -1,
        VAR_CODE_ADD,
        VAR_CODE_SUBTRACT,
        VAR_CODE_SET,
        VAR_CODE_RESET_TIMER,
        VAR_CODE_START_TIMER,
        VAR_CODE_STOP_TIMER,
        VAR_CODES_END
    };

    static enum_table<variable_codes> s_VarCodeEnum;   // Enumeration of the code types..
    static enum_table<variable_codes> s_TimerCodeEnum; // Enumeration of the code types..

    int  m_VarRaw; // Raw data of variable is cast into proper type (f32, u32, s32, xbool) at runtime...
    guid m_VarGuid;
    int  m_Code; //Action code
    int  m_GlobalIndex;
};
