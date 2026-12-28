#pragma once

#include "action_ai_base.h"
#include "../../../GlobalDictionary.h"

class action_ai_play_anim : public action_ai_base
{

public:
    action_ai_play_anim(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AI_PLAY_ANIM; }
    virtual const char*     GetTypeInfo() { return "Play a cinematic anim."; }
    virtual std::string     GetDescription();

    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

    virtual ai_action_types GetAIActionType() { return AI_PLAY_ANIMATION; }

    inline std::string GetAnimGroup();
    inline std::string GetAnimName();
    inline float       GetAnimBlendTime() { return m_AnimBlendTime; }
    inline float       GetAnimPlayTime() { return m_AnimPlayTime; }
    inline uint32_t    GetAnimFlags() { return m_AnimFlags; }
    inline bool        GetInterrupAI() { return m_InterruptAI; }

    inline int GetNextState() { return m_NextAiState; }

    guid GetScaledTargetGuid();

protected:
    object_affecter m_TargetAffecter;

    bool     m_InterruptAI;
    int      m_AnimGroupName; // Name of animation group
    int      m_AnimName;      // Name of animation to play
    float    m_AnimBlendTime; // Blend time
    float    m_AnimPlayTime;  // Number of cycles/seconds to play
    uint32_t m_AnimFlags;     // Animation control flags

    int m_NextAiState; // AI State to change too at end..
};

//=========================================================================

inline std::string action_ai_play_anim::GetAnimGroup()
{
    if (m_AnimGroupName != -1) {
        return g_StringMgr.GetString(m_AnimGroupName);
    } else {
        return "";
    }
}

//=========================================================================

inline std::string action_ai_play_anim::GetAnimName()
{
    if (m_AnimName != -1) {
        return g_StringMgr.GetString(m_AnimName);
    } else {
        return "";
    }
}
