#pragma once

#include "../CharacterState.h"
#include "../ResponseList.h"

class character_follow_state : public character_state
{
// enums
public:
    enum base_follow_phases
    {
        PHASE_FOLLOW_IDLE = PHASE_BASE_COUNT,
        PHASE_FOLLOW_RUN_TO_TARGET,
        PHASE_FOLLOW_WALK_TO_TARGET,
    };

// Functions
public:
                    character_follow_state    ( character& ourCharacter, character_state::states State );
    virtual         ~character_follow_state   ( void );
    virtual void    OnInit                  ( void );
    virtual void    OnEnter                 ( void );
    virtual void    OnThink                 ( void );
    virtual void    OnEnumProp              ( prop_enum&    List ) ;
    virtual bool   OnProperty(ObjectManager* objectManager, prop_query&   rPropQuery) ;
    virtual void    OnBeingShotAt           ( Object::type Type , guid ShooterID );

    virtual bool       IgnorePain          ( const pain& Pain )        { (void)Pain; return m_ResponseList.HasFlags(response_list::RF_INVINCIBLE); }
    virtual bool       IgnoreAlerts        ( void )                    { return m_ResponseList.HasFlags(response_list::RF_IGNORE_ALERTS); }    
    virtual bool       IgnoreSight         ( void )                    { return m_ResponseList.HasFlags(response_list::RF_IGNORE_SIGHT); }    
    virtual bool       IgnoreSound         ( void )                    { return m_ResponseList.HasFlags(response_list::RF_IGNORE_SOUND); }    
    virtual bool       IgnoreAttacks       ( void )                    { return m_ResponseList.HasFlags(response_list::RF_IGNORE_ATTACKS); }    

    // character state specific virtual functions
    virtual int     UpdatePhase             ( float DeltaTime );
    virtual void    ChangePhase             ( int newPhase );
    virtual character_state::states  UpdateState             ( float DeltaTime );

    // debugging information
    virtual const char*GetStateName ( void )    { return "CHARACTER_FOLLOW"; }    
    virtual const char*GetPhaseName ( int thePhase = PHASE_NONE );


protected:

    float     m_FollowDistance;
    response_list m_ResponseList;
    bool   m_SpottedSurpriseDone;
};

