#include "action_checkpoint.h"
#include "../../HudObject.h"
#include "../../../GlobalDictionary.h"
#include "../../../objectManager/ObjectManager.h"

action_checkpoint::action_checkpoint(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : actions_ex_base(ParentGuid, om, rm)
{
    m_CPTableName = -1;
    m_CPTitleName = -1;
}

bool action_checkpoint::Execute(float DeltaTime)
{
    // Display the text to the hud
    if ((m_CPTableName != -1) && (m_CPTitleName != -1)) {
        // IJB g_GameTextMgr.DisplayMessage(g_StringMgr.GetString(m_CPTableName), g_StringMgr.GetString(m_CPTitleName));
    }

    // Set the checkpoint!
    // IJB g_CheckPointMgr.SetCheckPoint(m_TriggerGuidRestore, m_TriggerGuidDebugSkip, m_CPTableName, m_CPTitleName);
    // IJB g_AudioMgr.Play("Dialog");

    // Auto save any changes made to the profile
    // IJB g_StateMgr.SilentSaveProfile();

    return true;
}

void action_checkpoint::OnEnumProp(prop_enum& List)
{
    slot_id SlotID = objectManager->GetFirst(Object::TYPE_HUD_OBJECT);

    if (SlotID == SLOT_NULL) {
        throw("No Hud Object specified in this project.");
    }

    HudObject&  Hud = HudObject::GetSafeType(*objectManager->GetObjectBySlot(SlotID));
    std::string TableString;
    Hud.GetBinaryResourceName(TableString);

    List.PropEnumEnum("String Table", TableString.c_str(), "Which table to get the string from.", 0);
    List.PropEnumString("Checkpoint Name", "The name of the title from the stringtable for the checkpoint.", 0);
    List.PropEnumGuid("Restore Trigger", "This GUID should point to the trigger that is to be executed upon restoration of this checkpoint.", 0);
    List.PropEnumGuid("DebugSkip Trigger", "This GUID should point to the trigger that is to be executed when you skip to checkpoint from the debug menu (happens before Restoration trigger and used primarily for player inventory changes).", 0);

    //object info
    actions_ex_base::OnEnumProp(List);
}

bool action_checkpoint::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (rPropQuery.VarGUID("Restore Trigger", m_TriggerGuidRestore)) {
        return true;
    }

    if (rPropQuery.VarGUID("DebugSkip Trigger", m_TriggerGuidDebugSkip)) {
        return true;
    }

    if (rPropQuery.IsVar("String Table")) {
        if (rPropQuery.IsRead()) {
            if (m_CPTableName >= 0) {
                rPropQuery.SetVarEnum(g_StringMgr.GetString(m_CPTableName));
            } else {
                rPropQuery.SetVarEnum("");
            }
        } else {

            m_CPTableName = g_StringMgr.Add(rPropQuery.GetVarEnum());
        }

        return true;
    }

    if (rPropQuery.IsVar("Checkpoint Name")) {
        if (rPropQuery.IsRead()) {
            if (m_CPTitleName >= 0) {
                std::string pString = g_StringMgr.GetString(m_CPTitleName);
                rPropQuery.SetVarString(pString, pString.length() + 1);
            } else {
                rPropQuery.SetVarString("", 1);
            }
        } else {
            m_CPTitleName = g_StringMgr.Add(rPropQuery.GetVarString());
        }

        return true;
    }

    if (actions_ex_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    return false;
}

std::string action_checkpoint::GetDescription()
{
    return "Checkpoint!";
}
