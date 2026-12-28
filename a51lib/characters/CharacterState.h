#pragma once

//#include "Navigation\Nav_Map.hpp"
#include "AlertPackage.h"
#include "ConversationPacket.h"
#include "../Guid.h"
#include "../loco/Loco.h"


#define PATCHVARIANT(type,label) type& m_##label


//=========================================================================
// CLASSES
//=========================================================================

const float k_MinAngleToMeleeFace = R_45;

//=========================================================================

class character;

// Base state class
class character_state : public prop_interface
{
// Enums
public:
// states
    enum states
    {
        STATE_NULL,
	    STATE_HOLD,

        STATE_IDLE,
        STATE_TRIGGER,
   
        STATE_ALERT,
        STATE_SEARCH,
    
        STATE_ATTACK,
        STATE_FLEE,
    
        STATE_DEATH,
        STATE_COVER,
    
        STATE_SURPRISE,
        STATE_FOLLOW,
        
        STATE_TURRET,
        STATE_ALARM,
    
        STATE_TOTAL
    };

    enum base_phases
    {
        PHASE_NONE = 0,
        PHASE_GOTO_NEAREST_CONNECTION,
        PHASE_DODGE_GRENADE_LEFT,
        PHASE_DODGE_GRENADE_RIGHT,
        PHASE_DODGE_GRENADE_RUN_AWAY,
        PHASE_GOTO_LEASH,
        PHASE_MESON_STUN,
        PHASE_PROJECTILE_ATTACHED, 
        PHASE_BASE_COUNT,
    };

    enum
    {
        NUM_PATH_NODES = 10
    };

    // Add/do what you want with this structure.
    // It's copied to the state as an optional parameter when calling
    // "character::SetupState(states State, character_state_info* pInfo )"
    struct character_state_info
    {
        // Data
        Vector3             m_TargetPos;     // User position
        guid                m_Guid;          // User guid
        loco::anim_type     m_AnimType;      // Use animation
        loco::move_style    m_MoveStyle;   // Move style
        states              m_NextState;     // User state1
        uint8_t             m_bOverride:1,
                            m_bValid:1;    // true if info is valid

        // Functions
        character_state_info()
        {
            Clear();
        }

        void Clear()
        {
            // Clear everything
            m_bValid    = false;
            m_NextState = STATE_NULL;
            m_TargetPos.Zero();
            m_Guid      = 0;
            m_AnimType  = loco::ANIM_NULL;
            m_MoveStyle = loco::MOVE_STYLE_WALK;
            m_bOverride = false;
        }
    };


// Functions
public:   
    character_state ( character& Character, states State );

    virtual void    OnInit          ( void )                        { }
    virtual void    OnEnter         ( void );
    virtual bool   OnExit          ( void )                        { return true; }
    virtual void    OnAdvance       ( float DeltaTime );  
    virtual void    OnThink         ( void );           
    virtual bool   OnPain          ( const pain& Pain );
    virtual void    OnBeingShotAt   ( Object::type Type , guid ShooterID );
    virtual void    OnHitByFriendly ( guid ShooterID  );
    virtual void    OnHitFriendly   ( guid FriendlyID );
    virtual bool   OnPlayFullBodyImpactAnim( loco::anim_type AnimType, float BlendTime, uint32_t Flags );
    virtual void    OnCoverChanged  ( guid NewCover ) { (void)NewCover; }
    virtual void    AutofireRequestSent( void )         {}
    virtual bool   CanReload       ( void )            { return true; }
//    virtual void    OnEntityProximity ( guid* EntityGuids , int EntityCount ) { (void)EntityGuids; (void)EntityCount; }    
    virtual void    OnEnumProp      ( prop_enum&    List )          {          }
    virtual bool   OnProperty(ObjectManager* objectManager, prop_query&   I)          { return false; }
    virtual void            OnGrenadeAlert  ( alert_package& Package );
    virtual void    OnRequestCoverFire( alert_package& Package )    { }
    
    virtual const char*GetStateName ( void );
    virtual const char*GetPhaseName ( int thePhase = PHASE_NONE );                        
    virtual float     GetAimerBlendScale( void )                      { return 1.0f; }
    inline  int     GetCurrentPhase ( void )                        { return m_CurrentPhase; }    

    // character state specific virtual functions

    // check if we want to be in a new phase
    virtual int     UpdatePhase     ( float DeltaTime );
    // change to the new phase
    virtual void    ChangePhase     ( int newPhase );                
    // check if we want to be in a new state
    virtual states  UpdateState     ( float DeltaTime)        { return STATE_NULL; }
    // get called after all updates this tick.
    virtual void    PostUpdate      ( void );
   
            states  GetStateType    ( void )                { return m_State; }    
            void    SetStateType    ( states newType )      { m_State = newType; }    

    virtual bool               IgnorePain      ( const pain& Pain ) { return false; }
    virtual bool               IgnoreAlerts    ( void )            { return false; }    
    virtual bool               IgnoreSight     ( void )            { return false; }
    virtual bool               IgnoreSound     ( void )            { return false; }    
    virtual bool               IgnoreAttacks   ( void )            { return false; }    

    virtual bool               IgnoreFullBodyFlinches( void )            { return false; }    
    virtual bool               IgnoreFlinches  ( void )            { return false; }    
    virtual bool               IgnoreFalling   ( void )            { return false; }
    virtual bool               IsMeleeingPlayer( void )            { return false; }
    
    virtual void                SetContext      ( void* pContext )  { }
    
            bool               AllowStateSwitching( void )         { return m_AllowStateSwitching; }    
// Data
    
public:
    character_state_info    m_Info;    // State specific user info
    float                   m_TimeInState;
    float                   m_TimeInPhase;
    states                  m_State;   // Type of state
    loco::move_style        m_MoveStyle; // move style for this state
    character_state*        m_pNext;   // Next in list
protected:

    guid                    m_EvadeFromGuid;
    float                   m_EvadeDelay;
    int                     m_CurrentPhase;
    int                     m_LastPhase;
    character&              m_CharacterBase;    
    uint8_t                 m_TookPainThisTick:1,
                            m_ShotAtThisTick:1,
                            m_HitFriendlyThisTick:1,
                            m_HitByFriendlyThisTick:1,
                            m_WantsToEvade:1,
                            m_AllowStateSwitching:1;
};
