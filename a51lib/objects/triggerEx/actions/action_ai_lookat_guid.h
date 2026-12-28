#pragma once

#include "action_ai_base.h"

class action_ai_lookat_guid : public action_ai_base
{
public:
    action_ai_lookat_guid(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AI_LOOKAT_GUID; }
    virtual const char*     GetTypeInfo() { return "Look at a particular guid."; }
    virtual std::string     GetDescription();

    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

    virtual ai_action_types GetAIActionType() { return AI_LOOK_AT_GUID; }

    guid         GetLookAtGuid();
    inline bool  GetHeadLookAt() { return m_HeadLookat; }
    inline float GetLookAtDist() { return m_SightDistance; }
    inline float GetLookAtFOV() { return m_SightFOV; }
    inline int   GetNextState() { return m_NextAiState; }

protected:
    object_affecter m_TargetAffecter;

    bool  m_HeadLookat;
    float m_SightDistance;
    float m_SightFOV;
    int   m_NextAiState; // AI State to change too at end..
};
