#pragma once

#include "action_ai_base.h"
#include "../../../GlobalDictionary.h"
#include "../../../characters/Character.h"
#include "../../../GlobalDictionary.h"

class action_ai_death : public action_ai_base
{
    // Defines
public:
    enum death_type
    {
        DEATH_TYPE_RAGDOLL,          // Go to ragdoll with force
        DEATH_TYPE_ANIM,             // Play specified death anim
        DEATH_TYPE_RAGDOLL_INACTIVE, // Go to frozen ragdoll
    };

    // Functions
public:
    action_ai_death(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AI_DEATH; }
    virtual const char*     GetTypeInfo() { return "Kills npc via ragdoll or by specific anim."; }
    virtual std::string     GetDescription();

    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

    virtual ai_action_types GetAIActionType() { return AI_DEATH; }

    death_type  GetDeathType();
    std::string GetAnimGroup();
    std::string GetAnimName();
    guid        GetRagdollForceLocation();
    float       GetRagdollForceAmount();
    float       GetRagdollForceRadius();
    virtual int GetNextState() { return character_state::STATE_DEATH; }

protected:
    death_type m_DeathType; // Type of death

    // Animation vars
    int m_AnimName;      // Name of animation to play
    int m_AnimGroupName; // Name of animation group

    // Ragdoll vars
    object_affecter m_RagdollForceLocation; // Marker for force direction
    float           m_RagdollForceAmount;   // Force amount
    float           m_RagdollForceRadius;   // Force radius
};

inline action_ai_death::death_type action_ai_death::GetDeathType()
{
    return m_DeathType;
}
inline std::string action_ai_death::GetAnimGroup()
{
    if (m_AnimGroupName != -1) {
        return g_StringMgr.GetString(m_AnimGroupName);
    } else {
        return "";
    }
}

inline std::string action_ai_death::GetAnimName()
{
    if (m_AnimName != -1) {
        return g_StringMgr.GetString(m_AnimName);
    } else {
        return "";
    }
}

inline guid action_ai_death::GetRagdollForceLocation()
{
    return m_RagdollForceLocation.GetGuid();
}

inline float action_ai_death::GetRagdollForceAmount()
{
    return m_RagdollForceAmount;
}

inline float action_ai_death::GetRagdollForceRadius()
{
    return m_RagdollForceRadius;
}
