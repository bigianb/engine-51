#include "trigger_meta_goto.h"
#include "../TriggerExObject.h"
#include "../../../GlobalDictionary.h"
#include "../../../SimpleUtils.h"

trigger_meta_goto::trigger_meta_goto(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : trigger_meta_base(ParentGuid, om, rm)
    , m_ConditionAffecter(om, false, 2)
    , m_Label(-1)
{
}

//=============================================================================

bool trigger_meta_goto::Execute(float DeltaTime)
{
    if (m_Label != -1) {
        if (m_ConditionAffecter.EvaluateConditions(m_TriggerGuid) == conditional_affecter::EVAL_COMMIT_IF) {
            if (!SetTriggerActionIndexToLabel(g_StringMgr.GetString(m_Label).c_str())) {
                m_bErrorInExecute = true;
            }
            //return false so we don't update the action index ptr
            return false;
        }
    }

    return true;
}

//=============================================================================

void trigger_meta_goto::OnEnumProp(prop_enum& rPropList)
{
    //order is important here
    m_ConditionAffecter.EnumPropConditionData(rPropList);
    m_ConditionAffecter.EnumPropConditions(rPropList);

    Object* pObject = NULL;
    if (SMP_UTIL_IsGuidOfType(objectManager, &pObject, m_TriggerGuid, trigger_ex_object::GetRTTI())) {
        trigger_ex_object* pTrigger = (trigger_ex_object*)pObject;
        char               LabelList[256];
        pTrigger->GetValidLabels(GetElse(), LabelList);
        rPropList.PropEnumEnum("Go To Label", LabelList, "Name of the label to jump to.", PROP_TYPE_MUST_ENUM);
    }

    trigger_meta_base::OnEnumProp(rPropList);
}

bool trigger_meta_goto::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (trigger_meta_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    //for backwards compatibility...
    if (rPropQuery.IsVar("Goto Label")) {
        if (rPropQuery.IsRead()) {
            if (m_Label >= 0) {
                rPropQuery.SetVarString(g_StringMgr.GetString(m_Label), 256);
            } else {
                rPropQuery.SetVarString("", 256);
            }
            return true;
        } else {
            if (strlen(rPropQuery.GetVarString()) > 0) {
                m_Label = g_StringMgr.Add(rPropQuery.GetVarString());
                return true;
            }
        }
    }

    if (rPropQuery.IsVar("Go To Label")) {
        if (rPropQuery.IsRead()) {
            if (m_Label >= 0) {
                rPropQuery.SetVarEnum(g_StringMgr.GetString(m_Label));
            } else {
                rPropQuery.SetVarEnum("");
            }
            return true;
        } else {
            if (strlen(rPropQuery.GetVarEnum()) > 0) {
                m_Label = g_StringMgr.Add(rPropQuery.GetVarEnum());
                return true;
            }
        }
    }

    if (m_ConditionAffecter.OnPropertyConditionData(rPropQuery)) {
        return true;
    }

    if (m_ConditionAffecter.OnPropertyConditions(rPropQuery)) {
        return true;
    }

    return false;
}

std::string trigger_meta_goto::GetDescription()
{
    std::string Info;

    if (m_Label == -1) {
        Info = "* GOTO Undefined";
    } else if (m_ConditionAffecter.GetConditionCount() > 0) {
        Info = std::string("* GOTO ") + g_StringMgr.GetString(m_Label) + " on CONDITION";
    } else {
        Info = std::string("* GOTO ") + g_StringMgr.GetString(m_Label);
    }

    return Info;
}

bool trigger_meta_goto::SetTriggerActionIndexToLabel(const char* pName)
{
    assert(m_TriggerGuid);
    Object* pObject = nullptr;
    if (SMP_UTIL_IsGuidOfType(objectManager, &pObject, m_TriggerGuid, trigger_ex_object::GetRTTI())) {
        trigger_ex_object* pTrigger = (trigger_ex_object*)pObject;
        return pTrigger->SetTriggerActionIndexToLabel(pName);
    }

    return false;
}
