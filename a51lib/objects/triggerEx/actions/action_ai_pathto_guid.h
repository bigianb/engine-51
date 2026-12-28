#pragma once

#include "action_ai_base.h"
#include "../../../loco/Loco.h"

class action_ai_pathto_guid : public action_ai_base
{
public:
    action_ai_pathto_guid(guid ParentGuid, ObjectManager* om, ResourceManager* rm);

    virtual action_ex_types GetType() { return GetTypeStatic(); }
    static action_ex_types  GetTypeStatic() { return TYPE_ACTION_AI_PATHTO_GUID; }
    virtual const char*     GetTypeInfo() { return "Path to a particular guid."; }
    virtual std::string     GetDescription();

    virtual bool Execute(float DeltaTime);

    virtual void OnEnumProp(prop_enum& rList);
    virtual bool OnProperty(ObjectManager* objectManager, prop_query& rPropQuery);

    virtual ai_action_types GetAIActionType() { return AI_PATHFIND_TO_GUID; }

    guid                    GetPathToGuid();
    inline float            GetDistance() { return m_Distance; }
    inline Radian           GetYawThreshold() { return m_YawThreshold; }
    inline loco::move_style GetMoveStyle() { return m_MoveToStyle; }
    inline int              GetNextState() { return m_NextAiState; }
    inline bool             GetAlignExact() { return m_bAlignExact; }
    inline bool             GetGotoExact() { return m_bGotoExact; }
    inline bool             GetRetreating() { return m_Retreating; }

protected:
    object_affecter  m_LocationAffecter;
    float            m_Distance;
    Radian           m_YawThreshold;
    loco::move_style m_MoveToStyle;
    int              m_NextAiState; // AI State to change too at end..
    bool             m_Retreating;
    bool             m_bAlignExact;
    bool             m_bGotoExact;
};
