// character_state : implementation file
/////////////////////////////////////////////////////////////////////////////

#include "CharacterState.h"
//#include "..\..\MiscUtils\SimpleUtils.hpp"
#include "God.h"
#include "Character.h"

inline void LOG_MESSAGE(...) {}

const float k_MinTimeReturntoNav = 0.5f; 

//=========================================================================
// CHARACTER_STATE
//=========================================================================

character_state::character_state( character& Character, states State ) :
    m_MoveStyle( loco::MOVE_STYLE_NULL ),
    m_CharacterBase( Character )
{
    // Keep state
    m_State = State ;

    // Clear next pointer
    m_pNext = NULL ;

    // Add to empty list?
    if (Character.m_pStateList == NULL)
    {
        // Make head of list
        Character.m_pStateList = this ;
    }
    else
    {
        // Find tail of list
        character_state* pTail = Character.m_pStateList ;
        assert(pTail) ;
        while(pTail->m_pNext)
            pTail = pTail->m_pNext ;

        // Add to tail
        pTail->m_pNext = this ;
    }

    m_EvadeDelay = 0.0f;
}

//=================================================================================================

void character_state::OnEnter()
{
    m_AllowStateSwitching = true;
    m_TookPainThisTick  = false;
    m_ShotAtThisTick    = false;
    m_HitFriendlyThisTick = false;
    m_HitByFriendlyThisTick = false;

    m_CurrentPhase      = PHASE_NONE;
    m_LastPhase         = PHASE_NONE;
    m_TimeInState       = 0.0f;
    m_TimeInPhase       = 0.0f;
    m_WantsToEvade      = false;

    m_EvadeDelay        = 0.0f;
    m_CharacterBase.GetLocoPointer()->SetAimerBlendSpeed( GetAimerBlendScale() );
}

//=================================================================================================

bool character_state::OnPain( const pain& Pain )
{
    if( IgnorePain(Pain) )
    {    
        return false;
    }
    else
    {
        m_TookPainThisTick = true;
        return true;
    }
}

//=================================================================================================

void character_state::OnBeingShotAt( Object::type ProjectileType, guid ShooterID )
{
    m_ShotAtThisTick = true;
}

//=========================================================================

void character_state::OnHitByFriendly( guid ShooterID )
{
    (void)ShooterID;
    m_HitByFriendlyThisTick = true;
}

//=========================================================================

void character_state::OnHitFriendly( guid FriendlyID )
{
    (void)FriendlyID;
    m_HitFriendlyThisTick = true;
}

//=================================================================================================

bool character_state::OnPlayFullBodyImpactAnim( loco::anim_type AnimType, float BlendTime, uint32_t Flags )
{
    // Lookup loco
    loco* pLoco = m_CharacterBase.GetLocoPointer();
    if( !pLoco )
        return false;
    
    // Try play anim
    return pLoco->PlayAnim( AnimType, BlendTime, Flags );
}

//=================================================================================================

void character_state::OnThink( )
{
}

//=================================================================================================

void character_state::OnAdvance( float DeltaTime )
{
    m_TimeInState += DeltaTime;
    m_TimeInPhase += DeltaTime;

    // update our current phase, returns the next phase if desired
    int newPhase = UpdatePhase(DeltaTime);    
    if( newPhase != 0 )
    {
        
        loco::move_style usedMoveStyle = m_MoveStyle;
        // reset us to the default movement style at the beginning of each phase
        // this allows a phase to change the move style for it's particular goal
        if( usedMoveStyle != loco::MOVE_STYLE_NULL )
        {
            if( m_CharacterBase.GetLocoPointer()->GetMoveStyle() == loco::MOVE_STYLE_CROUCHAIM ||
                m_CharacterBase.GetLocoPointer()->GetMoveStyle() == loco::MOVE_STYLE_RUNAIM ||
                m_CharacterBase.GetLocoPointer()->GetMoveStyle() == loco::MOVE_STYLE_PROWL )
            {
                if( usedMoveStyle == loco::MOVE_STYLE_RUN )
                {   
                    usedMoveStyle = loco::MOVE_STYLE_RUNAIM;
                }
                else if( usedMoveStyle == loco::MOVE_STYLE_CROUCH )
                {   
                    usedMoveStyle = loco::MOVE_STYLE_CROUCHAIM;
                }
            }

            if( m_CharacterBase.GetLocoPointer()->GetMoveStyle() != usedMoveStyle )
            {            
                m_CharacterBase.GetLocoPointer()->SetMoveStyle(usedMoveStyle);
            }
        }
        // turn off aiming and wanting to fire by default, must turn it on in the phases that want to use it
        m_CharacterBase.SetWantsToAim( false );
        m_CharacterBase.SetWantsToFirePrimary( false );
        m_CharacterBase.SetWantsToFireSecondary( false );
        m_CharacterBase.SetOverrideLookatMode( character::LOOKAT_NONE );
        m_CharacterBase.SetCrazyFire(false);
        // Reset delta scale
        m_CharacterBase.GetLocoPointer()->SetDeltaPosScale(Vector3(1,1,1)) ;

        if( m_CharacterBase.GetLogStateChanges() )
        {
            if( !m_CharacterBase.GetGoalCompleted() )
            {
                LOG_MESSAGE( "Character::PhaseChange","OldPhase %s: Time In Phase %f: New Phase %s: Completed = false", GetPhaseName(), m_TimeInPhase,GetPhaseName(newPhase) );
            }
            else if( m_CharacterBase.GetGoalSucceeded() )
            {
                LOG_MESSAGE( "Character::PhaseChange","OldPhase %s: Time In Phase %f: New Phase %s: Completed = true: Succeded = true", GetPhaseName(), m_TimeInPhase,GetPhaseName(newPhase) );
            }
            else 
            {
                LOG_MESSAGE( "Character::PhaseChange","OldPhase %s: Time In Phase %f: New Phase %s: Completed = true: Succeded = false: Reason = %s", GetPhaseName(), m_TimeInPhase,GetPhaseName(newPhase),m_CharacterBase.GetGoalFailedReason() );
            }
        }
        ChangePhase( newPhase );        
    }
}

//=================================================================================================

int character_state::UpdatePhase( float DeltaTime )
{
    (void)DeltaTime;
    int newPhase = PHASE_NONE;    
    m_AllowStateSwitching = true;
    // if we are out of our connections, we want to go to them them!!!!
    switch( m_CurrentPhase )
    {
    case PHASE_GOTO_NEAREST_CONNECTION:
        m_CharacterBase.CheckShooting();
        if( m_CharacterBase.GetGoalCompleted() )
        {
            if( m_CharacterBase.GetGoalSucceeded() )
            {            
                m_CurrentPhase = PHASE_NONE;
                m_LastPhase = PHASE_GOTO_NEAREST_CONNECTION;
                m_CharacterBase.RecalcPath();
            }
            else
            {
                return PHASE_GOTO_NEAREST_CONNECTION;
            }
        }
        else if( m_CharacterBase.GetInNavMap() )
        {
            m_CurrentPhase = PHASE_NONE;
            m_LastPhase = PHASE_GOTO_NEAREST_CONNECTION;
            m_CharacterBase.RecalcPath();
        }
        break;
    case PHASE_DODGE_GRENADE_LEFT:
        m_AllowStateSwitching = false;
        if( m_CharacterBase.GetGoalCompleted() )
        {
            m_CurrentPhase = PHASE_NONE;
            m_LastPhase = PHASE_DODGE_GRENADE_LEFT;
        }            
        break;
    case PHASE_DODGE_GRENADE_RIGHT:
        m_AllowStateSwitching = false;
        if( m_CharacterBase.GetGoalCompleted() )
        {
            m_CurrentPhase = PHASE_NONE;
            m_LastPhase = PHASE_DODGE_GRENADE_RIGHT;
        }            
        break;
    case PHASE_DODGE_GRENADE_RUN_AWAY:
        {
            Object *grenadeObject = m_CharacterBase.objectManager->GetObjectByGuid(m_EvadeFromGuid);
            if( !grenadeObject || m_CharacterBase.GetGoalCompleted() )
            {
                m_CurrentPhase = PHASE_NONE;
                m_LastPhase = PHASE_DODGE_GRENADE_RUN_AWAY;
            }
        }
        break;
    case PHASE_GOTO_LEASH:
        {
            if( m_CharacterBase.GetGoalCompleted() )
            {
                if( m_CharacterBase.GetGoalSucceeded() )
                {            
                    m_CurrentPhase = PHASE_NONE;
                    m_LastPhase = PHASE_GOTO_LEASH;
                }
                else if (m_CharacterBase.GetGoalFailedReason() != character::FAILED_GOAL_OUTSIDE_LEASH)
                {
                    return PHASE_GOTO_LEASH;
                }
            }
        }
        break;
    case PHASE_PROJECTILE_ATTACHED:
        if( m_CharacterBase.GetGoalCompleted() )
        {
            m_CurrentPhase = PHASE_NONE;
            m_LastPhase = PHASE_PROJECTILE_ATTACHED;
        }
        break;
    case PHASE_MESON_STUN:
        if( m_CharacterBase.GetGoalCompleted() )
        {
            m_CurrentPhase = PHASE_NONE;
            m_LastPhase = PHASE_MESON_STUN;
        }
        break;
    default:
        if( m_WantsToEvade )
        {
            m_EvadeDelay -= DeltaTime;   
        }

        if( m_CharacterBase.GetStartStunAnim() )
        {
            newPhase = PHASE_MESON_STUN;
        }
        else if( m_CharacterBase.GetProjectileAttached() &&
                 m_CharacterBase.HasAnim(loco::ANIM_PROJECTILE_ATTACHED) &&
                 m_CurrentPhase != PHASE_PROJECTILE_ATTACHED )
        {
            newPhase = PHASE_PROJECTILE_ATTACHED;
        }
        else if( m_WantsToEvade && 
            m_EvadeDelay <= 0.0f )
        {
            m_WantsToEvade = false;
            // we need to see if the grenade is to the left or right of us...
            // Time to run from the grenade.  Do some collision checks to see which way we want to go.
            Vector3 vCurPos = m_CharacterBase.GetPosition();
            Object *grenadeObject = m_CharacterBase.objectManager->GetObjectByGuid(m_EvadeFromGuid);
            if( !grenadeObject )
            {
                return PHASE_NONE;
            }

            Vector3 vToGrenade = grenadeObject->GetPosition() - vCurPos;
            Radian ourYaw = m_CharacterBase.GetLocoPointer()->GetYaw();
            Radian angleDiff = abs(x_MinAngleDiff(vToGrenade.GetYaw(),ourYaw));


            // if the grenade is already far away, then ignore.
            if( vToGrenade.LengthSquared() >= 800.0f * 800.0f )
            {
                return PHASE_NONE;
            }

            if( angleDiff < R_45 || angleDiff > R_135 )
            {
                return PHASE_DODGE_GRENADE_RUN_AWAY;
            }

            Vector3 forward(0.0f,ourYaw); 
            Vector3 left = forward.Cross(Vector3(0.0f,-1.0f,0.0f) );
            Vector3 right = forward.Cross( Vector3(0.0f,1.0f,0.0f) );
            if( right.Dot(vToGrenade) > left.Dot(vToGrenade) )
            {
                // evade left
                if( m_CharacterBase.HasAnim(loco::ANIM_GRENADE_EVADE_LEFT) )
                {                
                    return PHASE_DODGE_GRENADE_LEFT;
                }
                else
                {
                    return PHASE_DODGE_GRENADE_RUN_AWAY;
                }
            }
            else
            {
                // evade right
                if( m_CharacterBase.HasAnim(loco::ANIM_GRENADE_EVADE_RIGHT) )
                {                
                    return PHASE_DODGE_GRENADE_RIGHT;
                }
                else
                {
                    return PHASE_DODGE_GRENADE_RUN_AWAY;
                }
            }
        }
        if( m_CharacterBase.GetTimeOutofNavMap() >= k_MinTimeReturntoNav )
        {
            character::goal_info goalInfo = m_CharacterBase.GetCurrentGoalInfo();
            if( g_NavMap.GetNearestConnection(m_CharacterBase.GetPosition()) != NULL_NAV_SLOT &&
                goalInfo.m_GoalType != character::GOAL_PLAY_ANIMATION &&
                goalInfo.m_GoalType != character::GOAL_PLAY_ANIMATION_SCALED_TO_TARGET &&
                goalInfo.m_GoalType != character::GOAL_SAY_DIALOG )
            {
                return PHASE_GOTO_NEAREST_CONNECTION;
            }
        }
        if ((m_CharacterBase.GetLeashGuid()!= 0) 
            && (m_CharacterBase.GetLeashDistance()> 0)
            && (m_CharacterBase.GetGoalCompleted()))
        {
            Object* pObj = m_CharacterBase.objectManager->GetObjectByGuid( m_CharacterBase.GetLeashGuid() );
            if (pObj)
            {
                float Dist = (m_CharacterBase.GetPosition() - pObj->GetPosition()).Length();
                if (Dist > m_CharacterBase.GetLeashDistance() )
                {
                    return PHASE_GOTO_LEASH;
                }
            }
        }
        break;        
    }
    return newPhase;
}

//=================================================================================================

void character_state::ChangePhase( int newPhase )
{
    nav_connection_slot_id closestConnectionID;
    ng_connection2 closestConnection;
    Vector3 closestLocation;
    Vector3 toLocation;

    switch( newPhase ) 
    {
    case PHASE_GOTO_NEAREST_CONNECTION:
        closestConnectionID = g_NavMap.GetNearestConnection( m_CharacterBase.GetPosition() );
        closestConnection = g_NavMap.GetConnectionByID(closestConnectionID);
        closestLocation = g_NavMap.GetNearestPointOnConnection( closestConnectionID,m_CharacterBase.GetPosition() );
        toLocation = closestLocation - m_CharacterBase.GetPosition();
        // erase the Y value.
        toLocation.y = 0.0f;

        // we want to try to move 1 meter inside the connection.
        if( closestConnection.GetWidth() < 200.0f )
        {
            toLocation.NormalizeAndScale( closestConnection.GetWidth()/2.0f );
        }
        else
        {        
            toLocation.NormalizeAndScale( 100.0f );
        }

        closestLocation += toLocation;
        m_CharacterBase.SetGotoLocationGoal( closestLocation, loco::MOVE_STYLE_NULL, 0.0f, true );
    	break;
    case PHASE_DODGE_GRENADE_LEFT:
        m_CharacterBase.SetPlayAnimationGoal(loco::ANIM_GRENADE_EVADE_LEFT);
        m_CharacterBase.PlayDialog(character::DIALOG_GRENADE_SPOT);
        break;
    case PHASE_DODGE_GRENADE_RIGHT:
        m_CharacterBase.SetPlayAnimationGoal(loco::ANIM_GRENADE_EVADE_RIGHT);
        m_CharacterBase.PlayDialog(character::DIALOG_GRENADE_SPOT);
        break;
    case PHASE_DODGE_GRENADE_RUN_AWAY:
        m_CharacterBase.SetRetreatFromTargetGoal( m_EvadeFromGuid,Vector3(0.0f,0.0f,0.0f),loco::MOVE_STYLE_NULL,1000.0f,false );
        m_CharacterBase.PlayDialog( character::DIALOG_GRENADE_SPOT );
        m_CharacterBase.SetOverrideLookatMode( character::LOOKAT_NAVIGATION );
        break;
    case PHASE_PROJECTILE_ATTACHED:
        m_CharacterBase.SetPlayAnimationGoal(loco::ANIM_PROJECTILE_ATTACHED);
        break;
    case PHASE_GOTO_LEASH:
        {
            Object* pObj = m_CharacterBase.objectManager->GetObjectByGuid( m_CharacterBase.GetLeashGuid() );
            if (NULL == pObj)
            {
                m_CharacterBase.SetIdleGoal();
            }
            else
            {
                m_CharacterBase.SetGotoLocationGoal( pObj->GetPosition(), loco::MOVE_STYLE_NULL, m_CharacterBase.GetLeashDistance() * 0.8f, false );
            }
        }
        break;
    case PHASE_MESON_STUN:
        m_CharacterBase.SetPlayAnimationGoal( loco::ANIM_MESON_STUN, DEFAULT_BLEND_TIME, loco::ANIM_FLAG_PLAY_TYPE_TIMED, m_CharacterBase.GetStunTimer() );
        m_CharacterBase.StunAnimStarted();
        break;
    }

    // keep track of our last different phase.
    if( m_CurrentPhase != newPhase )
    {    
        m_LastPhase = m_CurrentPhase;
    }
    m_CurrentPhase = newPhase;
    m_TimeInPhase = 0.0f;
}

void character_state::PostUpdate()
{
    m_TookPainThisTick  = false;
    m_ShotAtThisTick    = false;
    m_HitFriendlyThisTick = false;
    m_HitByFriendlyThisTick = false;
}


const char* character_state::GetStateName( void )
{    
    return "NEED NAME";
}

//=================================================================================================

const char* character_state::GetPhaseName( int thePhase )
{
    int namedPhase = thePhase;
    if( namedPhase == PHASE_NONE )
    {
        namedPhase = m_CurrentPhase;
    }

    switch( namedPhase ) 
    {
    case PHASE_GOTO_NEAREST_CONNECTION:
        return "PHASE_GOTO_NEAREST_CONNECTION";
    	break;
    case PHASE_DODGE_GRENADE_LEFT:
        return "PHASE_DODGE_GRENADE_LEFT";
    	break;
    case PHASE_DODGE_GRENADE_RIGHT:
        return "PHASE_DODGE_GRENADE_RIGHT";
    	break;
    case PHASE_DODGE_GRENADE_RUN_AWAY:
        return "PHASE_DODGE_GRENADE_RUN_AWAY";
        break;
    case PHASE_GOTO_LEASH:
        return "PHASE_GOTO_LEASH";
    case PHASE_MESON_STUN:
        return "PHASE_MESON_STUN";
    case PHASE_PROJECTILE_ATTACHED:
        return "PHASE_PROJECTILE_ATTACHED";
        break;
    }
    
    return "**PHASE NEEDS NAME**";
}

//=================================================================================================

void character_state::OnGrenadeAlert( alert_package& Package )
{
    // there is a grenade near us... 
    // we want to go to grenade evade!
    m_WantsToEvade = true;
    m_EvadeDelay = x_frand( 0.0f,0.4f );
    m_EvadeFromGuid = Package.m_Cause;    
}

