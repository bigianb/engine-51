
#include "action_ai_play_anim.h"
#include "../../../characters/Character.h"
#include "../../../loco/LocoUtil.h"

action_ai_play_anim::action_ai_play_anim(guid ParentGuid, ObjectManager* om, ResourceManager* rm)
    : action_ai_base(ParentGuid, om, rm)
    , m_InterruptAI(true)
    , m_AnimGroupName(-1)
    , m_AnimName(-1)
    , m_AnimBlendTime(DEFAULT_BLEND_TIME)
    , m_AnimPlayTime(1.0f)
    , m_AnimFlags(0)
    , m_NextAiState(character_state::STATE_IDLE)
{
}

void action_ai_play_anim::OnEnumProp(prop_enum& rPropList)
{
    action_ai_base::OnEnumProp(rPropList);

    // Add loco animation properties
    LocoUtil_OnEnumPropAnimFlags(rPropList,
                                 loco::ANIM_FLAG_PLAY_TYPE_ALL |
                                     loco::ANIM_FLAG_END_STATE_ALL |
                                     loco::ANIM_FLAG_INTERRUPT_BLEND |
                                     loco::ANIM_FLAG_TURN_OFF_AIMER |
                                     loco::ANIM_FLAG_MASK_TYPE_ALL |
                                     loco::ANIM_FLAG_RESTART_IF_SAME_ANIM,
                                 m_AnimFlags);

    if (!m_bIsBlockingAction) {
        rPropList.PropEnumBool("Interrupt AI", "Are we interrupting the flow of the AI to play this anim, NOTE can't block on this action if false?", 0);
    }
    rPropList.PropEnumFloat("AnimBlendTime", "Time to blend into the anim", 0);

    m_TargetAffecter.OnEnumProp(rPropList, "Scaled To Target");

    if (m_TriggerGuid) {
        rPropList.PropEnumEnum("Next State", character::GetStatesEnum(), "State to transition the AI to after the action is complete.", 0);
    }
}

bool action_ai_play_anim::OnProperty(ObjectManager* objectManager, prop_query& rPropQuery)
{
    if (action_ai_base::OnProperty(objectManager, rPropQuery)) {
        return true;
    }

    // Check for loco animation property
    if (LocoUtil_OnPropertyAnimFlags(rPropQuery,
                                     m_AnimGroupName,
                                     m_AnimName,
                                     m_AnimFlags,
                                     m_AnimPlayTime)) {
        return true;
    }

    if (rPropQuery.VarFloat("AnimBlendTime", m_AnimBlendTime)) {
        return true;
    } else if (rPropQuery.VarBool("Interrupt AI", m_InterruptAI)) {
        return true;
    } else if (m_TargetAffecter.OnProperty(rPropQuery, "Scaled To Target")) {
        return true;
    } else if (rPropQuery.IsVar("Next State")) {
        if (rPropQuery.IsRead()) {
            rPropQuery.SetVarEnum(character::GetStateName(m_NextAiState));
            return true;
        } else {
            const char* pString = rPropQuery.GetVarEnum();
            m_NextAiState = (int)character::GetStateByName(pString);
            return true;
        }
    }

    return false;
}

std::string action_ai_play_anim::GetDescription()
{
    std::string AnimText;
    if (m_AnimName == -1) {
        AnimText = "Unknown";
    } else {
        AnimText = g_StringMgr.GetString(m_AnimName);
    }

    return std::string(GetAIName()) + " Play Anim " + AnimText;
}

guid action_ai_play_anim::GetScaledTargetGuid()
{
    guid Target = 0;

    Object* pObject = m_TargetAffecter.GetObjectPtr(objectManager);
    if (pObject) {
        Target = pObject->GetGuid();
    }
    return Target;
}
