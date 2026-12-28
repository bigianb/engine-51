#pragma once

#include "../CharacterState.h"
#include "../../objects/triggerEx/actions/action_ai_base.h"
#include "../ResponseList.h"

class character_trigger_state : public character_state
{
public:
    enum base_trigger_phases
    {
        PHASE_TRIGGER_ATTACK_TARGET = PHASE_BASE_COUNT,
        PHASE_TRIGGER_GOTO_TARGET,
        PHASE_TRIGGER_LOOKAT_TARGET,
        PHASE_TRIGGER_TURNTO_LOCATION,
        PHASE_TRIGGER_DIALOG,
        PHASE_TRIGGER_DO_ACTION,
        PHASE_TRIGGER_SEARCH_FOR_TARGET,
        PHASE_TRIGGER_DEATH,
    };

    struct PathfindData
    {
        float         m_Distance;
        Radian      m_YawDifference;
        bool       m_Retreating;
        loco::move_style    m_MoveStyle;
    };
    
    struct LookatData
    {
        bool       m_LookatHead;
        float         m_LookatFOV;
        float         m_LookatDistance;
    };

    struct DialogData
    {
        char        m_AnimGroupName[64];
        char        m_AnimName[64];   
        char        m_SoundName[64];
        float         m_AnimBlendTime;
        uint32_t         m_AnimFlags;  
        bool       m_BlockOnDialog;
        bool       m_KillAnim;
        uint8_t          m_SoundFlags;
    };

    struct PlayAnimData
    {
        char        m_AnimGroupName[64];
        char        m_AnimName[64];   
        float         m_AnimBlendTime;
        float         m_AnimPlayTime;
        uint32_t         m_AnimFlags;  
    };

    struct DeathData
    {
        char        m_AnimGroupName[64];
        char        m_AnimName[64]; 
        int         m_DeathType;  
        float         m_RagdollForceAmount;    
        float         m_RagdollForceRadius;    
    };
    
    union UnionData
    {
        PathfindData    m_PathfindData;
        LookatData      m_LookatData;
        DialogData      m_DialogData;
        PlayAnimData    m_PlayAnimData;
        DeathData       m_DeathData;
    };

    struct TriggerData
    {
        TriggerData()   
        {
            m_ActionFocus   = 0;
            m_NextAiState   = 0;
            m_TriggerGuid   = 0;
            m_TaskListGuid  = 0;
            m_MustSucceed   = false;
            m_Blocking      = false;
            m_ActionType    = action_ai_base::AI_ACTION_NULL;
        }
        UnionData           m_UnionData;
        guid                m_ActionFocus;      //for pathfid, attack, look at, and as the scaled target for play anim
        int                 m_NextAiState;
        guid                m_TriggerGuid;
        guid                m_TaskListGuid;
        response_list       m_ResponseList;
        bool               m_MustSucceed;
        bool               m_Blocking;

        action_ai_base::ai_action_types     m_ActionType;
    };

// Construction / destruction
	character_trigger_state   ( character& Character, states State );

    virtual void        OnEnter                 ( void ) ;
    virtual int         UpdatePhase             ( float DeltaTime );
    virtual void        ChangePhase             ( int newPhase );
    virtual character_state::states  UpdateState( float DeltaTime );
    
    virtual void        OnThink             ( void );
    virtual bool       OnExit              ( void ) ;
     
    virtual void        OnRender            ( void );
   
    virtual void        OnEnumProp          ( prop_enum&    List ) ;
    virtual bool       OnProperty(ObjectManager* objectManager, prop_query&   rPropQuery) ;

    virtual bool       IgnorePain          ( const pain& Pain )        { return m_TriggerData.m_ResponseList.HasFlags(response_list::RF_INVINCIBLE); }
    virtual bool       IgnoreAlerts        ( void )                    { return m_TriggerData.m_ResponseList.HasFlags(response_list::RF_IGNORE_ALERTS); }    
    virtual bool       IgnoreSight         ( void )                    { return m_TriggerData.m_ResponseList.HasFlags(response_list::RF_IGNORE_SIGHT); }    
    virtual bool       IgnoreSound         ( void )                    { return m_TriggerData.m_ResponseList.HasFlags(response_list::RF_IGNORE_SOUND); }    
    virtual bool       IgnoreAttacks       ( void )                    { return m_TriggerData.m_ResponseList.HasFlags(response_list::RF_IGNORE_ATTACKS); }    
    virtual bool       IgnoreFlinches      ( void );            

    virtual bool       OnPain              ( const pain& Pain );
            void        SetTriggerData      ( TriggerData triggerData )         { m_TriggerData = triggerData; }
            TriggerData GetTriggerData      ( void )                            { return m_TriggerData; }
            bool       GetTaskCompleted    ( void )                            { return m_TaskCompleted; }
            guid        GetTriggerGuid      ( void )                            { return m_TriggerData.m_TriggerGuid; }

    virtual const char*GetStateName ( void )                        { return "TRIGGER STATE"; }
    virtual const char*GetPhaseName ( int thePhase = PHASE_NONE );
            void        SetPostTriggerTarget ( guid target ) { m_PostTriggerTarget = target; }
    

protected:

    TriggerData             m_TriggerData;
    bool                   m_TaskCompleted;
    float                     m_BaseAnimPlayRate;
    guid                    m_PostTriggerTarget;
};

