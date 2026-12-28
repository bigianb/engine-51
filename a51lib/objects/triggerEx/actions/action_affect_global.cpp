#include "action_affect_global.h"
#include "../../../xfiles/x_plus.h"
#include "../../../GlobalVariablesManager.h"
#include "../../../GlobalDictionary.h"

action_affect_global::action_affect_global(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
    , m_VarRaw(0)
    , m_VarGuid(0)
    , m_Code(INVALID_VAR_CODES)
    , m_GlobalIndex(-1)
{
}

bool action_affect_global::Execute(float DeltaTime)
{
    xhandle rHandle;

    if (m_GlobalIndex >= 0) {
        if (g_VarMgr.GetVarHandle(g_StringMgr.GetString(m_GlobalIndex), &rHandle)) {
            switch (g_VarMgr.GetType(rHandle)) {
            case var_mngr::TYPE_FLOAT:
            {
                float  GlobalValue = g_VarMgr.GetFloat(rHandle);
                float& FloatValue = *((float*)&m_VarRaw);

                switch (m_Code) {
                case VAR_CODE_ADD:
                    g_VarMgr.SetFloat(rHandle, GlobalValue + FloatValue);
                    return true;
                case VAR_CODE_SUBTRACT:
                    g_VarMgr.SetFloat(rHandle, GlobalValue - FloatValue);
                    return true;
                case VAR_CODE_SET:
                    g_VarMgr.SetFloat(rHandle, FloatValue);
                    return true;
                }
            } break;
            case var_mngr::TYPE_INT:
            {
                int  GlobalValue = g_VarMgr.GetInt(rHandle);
                int& IntValue = *((int*)&m_VarRaw);

                switch (m_Code) {
                case VAR_CODE_ADD:
                    g_VarMgr.SetInt(rHandle, GlobalValue + IntValue);
                    return true;
                case VAR_CODE_SUBTRACT:
                    g_VarMgr.SetInt(rHandle, GlobalValue - IntValue);
                    return true;
                case VAR_CODE_SET:
                    g_VarMgr.SetInt(rHandle, IntValue);
                    return true;
                }
            } break;
            case var_mngr::TYPE_BOOL:
            {
                bool& BoolValue = *((bool*)&m_VarRaw);
                g_VarMgr.SetBool(rHandle, BoolValue);
                return true;
            } break;
            default:
                break;
            }
        }

        if (g_VarMgr.GetGuidHandle(g_StringMgr.GetString(m_GlobalIndex), &rHandle)) {
            g_VarMgr.SetGuid(rHandle, m_VarGuid);
            return true;
        }

        if (g_VarMgr.GetTimerHandle(g_StringMgr.GetString(m_GlobalIndex), &rHandle)) {
            switch (m_Code) {
            case VAR_CODE_RESET_TIMER:
                g_VarMgr.ResetTimer(rHandle);
                return true;
            case VAR_CODE_START_TIMER:
                g_VarMgr.StartTimer(rHandle);
                return true;
            case VAR_CODE_STOP_TIMER:
                g_VarMgr.StopTimer(rHandle);
                return true;
            };
        }
    }

    //failure
    m_bErrorInExecute = true;
    return (!RetryOnError());
}

int action_affect_global::GetVariableType()
{
    if (m_GlobalIndex < 0) {
        return var_mngr::GLOBAL_NULL;
    }

    xhandle rHandle;
    if (g_VarMgr.GetVarHandle(g_StringMgr.GetString(m_GlobalIndex), &rHandle)) {
        var_mngr::variable_types Type = g_VarMgr.GetType(rHandle);
        switch (Type) {
        case var_mngr::TYPE_FLOAT:
            return var_mngr::GLOBAL_FLOAT;
            break;
        case var_mngr::TYPE_INT:
            return var_mngr::GLOBAL_INT;
            break;
        case var_mngr::TYPE_BOOL:
            return var_mngr::GLOBAL_BOOL;
            break;
        case var_mngr::TYPE_NULL:
        case var_mngr::VARIABLE_TYPES_END:
            break;
        }
    }

    if (g_VarMgr.GetGuidHandle(g_StringMgr.GetString(m_GlobalIndex), &rHandle)) {
        return var_mngr::GLOBAL_GUID;
    }

    if (g_VarMgr.GetTimerHandle(g_StringMgr.GetString(m_GlobalIndex), &rHandle)) {
        return var_mngr::GLOBAL_TIMER;
    }

    return var_mngr::GLOBAL_NULL;
}

//=============================================================================

void action_affect_global::OnEnumProp(prop_enum& rPropList)
{
    actions_ex_base::OnEnumProp(rPropList);

    rPropList.PropEnumExternal("Variable", "global\0global_all",
                               "Which global Variable to affect.", PROP_TYPE_MUST_ENUM);

    rPropList.PropEnumInt("Code", "", PROP_TYPE_DONT_SHOW);

    var_mngr::global_types Type = (var_mngr::global_types)GetVariableType();
    switch (Type) {
    case var_mngr::GLOBAL_FLOAT:
        rPropList.PropEnumEnum("Operation", "Add\0Subtract\0Set To\0", "Options available to this action.", PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumFloat("Float Op", "Floating point value.", 0);
        break;
    case var_mngr::GLOBAL_INT:
        rPropList.PropEnumEnum("Operation", "Add\0Subtract\0Set To\0", "Options available to this action.", PROP_TYPE_MUST_ENUM);
        rPropList.PropEnumInt("Int Op", "Interger value.", 0);
        break;
    case var_mngr::GLOBAL_BOOL:
        rPropList.PropEnumBool("Set Bool", "Set this global to this Boolean value.", 0);
        break;
    case var_mngr::GLOBAL_TIMER:
        rPropList.PropEnumEnum("Operation", "Reset Timer\0Start Timer\0Stop Timer\0", "Options available to this action.", PROP_TYPE_MUST_ENUM);
        break;
    case var_mngr::GLOBAL_GUID:
        rPropList.PropEnumGuid("Set Guid", "Set this global to this guid value.", 0);
        break;
    case var_mngr::GLOBAL_NULL:
    case var_mngr::GLOBAL_END:
        break;
    }
}

//=============================================================================

bool action_affect_global::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    if (rPropQuery.VarFloat("Float Op", *((float*)&m_VarRaw))) {
        return true;
    }

    if (rPropQuery.VarInt("Int Op", m_VarRaw)) {
        return true;
    }

    if (rPropQuery.VarBool("Set Bool", *((bool*)&m_VarRaw))) {
        return true;
    }

    if (rPropQuery.VarGUID("Set Guid", m_VarGuid)) {
        return true;
    }

    if (rPropQuery.IsVar("Operation")) {
        if (rPropQuery.IsRead()) {
            switch (m_Code) {
            case VAR_CODE_ADD:
                rPropQuery.SetVarEnum("Add");
                break;
            case VAR_CODE_SUBTRACT:
                rPropQuery.SetVarEnum("Subtract");
                break;
            case VAR_CODE_SET:
                rPropQuery.SetVarEnum("Set To");
                break;
            case VAR_CODE_RESET_TIMER:
                rPropQuery.SetVarEnum("Reset Timer");
                break;
            case VAR_CODE_START_TIMER:
                rPropQuery.SetVarEnum("Start Timer");
                break;
            case VAR_CODE_STOP_TIMER:
                rPropQuery.SetVarEnum("Stop Timer");
                break;
            default:
                rPropQuery.SetVarEnum("INVALID");
                break;
            }

            return true;
        } else {
            const char* pString = rPropQuery.GetVarEnum();

            if (x_stricmp(pString, "Add") == 0) {
                m_Code = VAR_CODE_ADD;
            } else if (x_stricmp(pString, "Subtract") == 0) {
                m_Code = VAR_CODE_SUBTRACT;
            } else if (x_stricmp(pString, "Set To") == 0) {
                m_Code = VAR_CODE_SET;
            } else if (x_stricmp(pString, "Reset Timer") == 0) {
                m_Code = VAR_CODE_RESET_TIMER;
            } else if (x_stricmp(pString, "Start Timer") == 0) {
                m_Code = VAR_CODE_START_TIMER;
            } else if (x_stricmp(pString, "Stop Timer") == 0) {
                m_Code = VAR_CODE_STOP_TIMER;
            }

            return true;
        }
    }

    if (rPropQuery.IsVar("Variable")) {
        if (rPropQuery.IsRead()) {
            if (m_GlobalIndex >= 0) {
                rPropQuery.SetVarExternal(g_StringMgr.GetString(m_GlobalIndex));
            } else {
                rPropQuery.SetVarExternal("", 256);
            }
            return true;
        } else {
            if (strlen(rPropQuery.GetVarExternal()) > 0) {
                m_GlobalIndex = g_StringMgr.Add(rPropQuery.GetVarExternal());

                var_mngr::global_types Type = (var_mngr::global_types)GetVariableType();
                switch (Type) {
                case var_mngr::GLOBAL_FLOAT:
                case var_mngr::GLOBAL_INT:
                case var_mngr::GLOBAL_BOOL:
                case var_mngr::GLOBAL_GUID:
                    m_Code = VAR_CODE_SET;
                    break;
                case var_mngr::GLOBAL_TIMER:
                    m_Code = VAR_CODE_RESET_TIMER;
                    break;
                case var_mngr::GLOBAL_NULL:
                case var_mngr::GLOBAL_END:
                    break;
                }

                m_VarGuid = 0;
                m_VarRaw = 0;

                return true;
            }
        }
    }

    if (rPropQuery.VarInt("Code", m_Code)) {
        return true;
    }

    return false;
}

std::string action_affect_global::GetDescription(void)
{
    std::string Info;

    if (m_GlobalIndex == -1) {
        Info = "Affect Unknown Global";
    } else {
        switch (m_Code) {
        case VAR_CODE_ADD:
            Info = std::string("Add to ") + g_StringMgr.GetString(m_GlobalIndex);
            break;
        case VAR_CODE_SUBTRACT:
            Info = std::string("Subtract from ") + g_StringMgr.GetString(m_GlobalIndex);
            break;
        case VAR_CODE_SET:
            Info = std::string("Set ") + g_StringMgr.GetString(m_GlobalIndex);
            break;
        case VAR_CODE_RESET_TIMER:
            Info = std::string("Reset ") + g_StringMgr.GetString(m_GlobalIndex);
            break;
        case VAR_CODE_START_TIMER:
            Info = std::string("Start ") + g_StringMgr.GetString(m_GlobalIndex);
            break;
        case VAR_CODE_STOP_TIMER:
            Info = std::string("Stop ") + g_StringMgr.GetString(m_GlobalIndex);
            break;
        case INVALID_VAR_CODES:
            Info = "Affect Unknown Global";
            break;
        }
    }

    return Info;
}
