#include "Pickup.h"
#include "../objectManager/ObjectManager.h"
#include "Actor.h"
/*
#include "CollisionMgr\CollisionMgr.hpp"

#include "Inventory/Inventory2.hpp"
#include "Objects/Player.hpp"
#include "../Support/NetworkMgr/NetworkMgr.hpp"
#include "NetworkMgr/GameMgr.hpp"
*/

#define FADEIN_TIME  1.0f
#define FADEOUT_TIME 0.4f

//=========================================================================

static struct pickup_desc : public object_desc
{
    pickup_desc( void ) : object_desc( Object::TYPE_PICKUP, 
        "Pickup",
        "PICKUPS",
        Object::ATTR_SPACIAL_ENTRY      |
        Object::ATTR_NEEDS_LOGIC_TIME   |
        Object::ATTR_SOUND_SOURCE		|
        Object::ATTR_RENDERABLE			|
        Object::ATTR_COLLIDABLE         |
        Object::ATTR_COLLISION_PERMEABLE|
        Object::ATTR_BLOCKS_PLAYER,
        FLAGS_GENERIC_EDITOR_CREATE | 
        FLAGS_IS_DYNAMIC            |
        FLAGS_BURN_VERTEX_LIGHTING )
    {
    }

    virtual Object* Create( ObjectManager* om, collision_mgr*, ResourceManager* rm ) { return new pickup(om); }

} s_PickupDesc;

const object_desc& pickup::GetObjectType(  )
{
    return s_PickupDesc;
}

const object_desc& pickup::GetTypeDesc(  ) const
{
    return s_PickupDesc;
}

#define CREATE_NET_OBJECT( ObjDesc, NetType ) \
                objectManager->CreateObject( ObjDesc )

pickup* pickup::CreatePickup( ObjectManager* om,
                            guid              OriginGuid,
                              int               OriginNetSlot,
                              inven_item        Item,
                              float               Amount,
                              float               DecayTime,
                              const Vector3&    Position,
                              const Radian3&    Orientation,
                              const Vector3&    Velocity,
                              int               Zone1,
                              int               Zone2 )
{
    // Get the name of the geom for the pickup to create
    const char* pGeomName = inventory2::ItemToPickupGeomName( Item, Amount );
    assert( pGeomName );

    // Did we get a valid name?
    if( pGeomName )
    {
        // Create a pickup
        guid PickupGuid = om->CreateObject(pickup::GetObjectType() );
        pickup* pPickup = (pickup*)om->GetObjectByGuid( PickupGuid );
        assert( pPickup );
        if( pPickup )
        {
            pPickup->m_Item   = Item;
            pPickup->m_Amount = Amount;

            // net_proj setup
            // IJB pPickup->SetOrigin( OriginGuid, OriginNetSlot );
            // IJB pPickup->SetStart( Position, Orientation, Velocity, Zone1, Zone2, 980.0f );

            // Get a Geom to render
            pPickup->SetupRigidGeom( pGeomName );

            // Setup either Decaying or Idle
            pPickup->m_DecayTime = DecayTime;
            if( pPickup->m_DecayTime > 0.0f )
            {
                pPickup->m_Timer = pPickup->m_DecayTime;
                pPickup->m_State = STATE_DECAYING;
            }
            else
            {
                pPickup->m_Timer = 0.0f;

/*
                if( GameMgr.IsGameMultiplayer() )
                {
                    pPickup->m_State = STATE_WAIT_RESPAWN;
                }
                else
*/
                {
                    pPickup->m_State = STATE_IDLE;
                }
            }

            // This is a dynamically created pickup
            pPickup->m_IsDynamic = true;
            pPickup->m_bTakeable = true;
        }

/*
        if( GameMgr.IsGameMultiplayer() )
        {
            // Real fast now.
            pPickup->m_Inst.StartFade( 1, 0.1f );
        }
      */
        // IJB pPickup->m_NetDirtyBits |= DIRTY_ALL;


        // Return it
        return pPickup;
    }
    else
    {
        //LOG_ERROR( "pickup::CreatePickup", "Attempting to create a pickup for '%s'", inventory2::ItemToName( Item ) );
    }

    // Failed
    return nullptr;
}

//==============================================================================

pickup::pickup( ObjectManager* om ) : Object(om),
    m_Item              ( INVEN_NULL ),
    m_Amount            ( 0 ),
    m_State             ( pickup::STATE_WAIT_RESPAWN ),
    m_IsDynamic         ( false ),
	m_RespawnTime       ( -1.0f ),
    m_DecayTime         ( -1.0f ),
    m_Timer             ( 0.1f  ),
    m_PlayerIndex       ( -1    ),
	m_bIsActive         ( true  ),
    m_bHideWhileInactive( false ),
    m_bHasBeenPickedup  ( false ),
	m_bTakeable         ( true  ),
    m_MinPlayers        ( 0     ),
    m_MaxPlayers        ( 32    ),
    m_bSpins            ( true  ),
    m_Rotation          ( R_0   )
{
    // IJB m_bIsLargeProjectile = true;

    /*
    if( GameMgr.IsGameMultiplayer() )
    {
        m_Inst.StartFade( 1, 0.1f );
    }
*/
    m_GeomL2W.Identity();
}


pickup::~pickup()
{
}

void pickup::OnEnumProp( prop_enum&  rPropList )
{
    net_proj::OnEnumProp( rPropList );
    m_Inst.OnEnumProp ( rPropList );

    rPropList.PropEnumHeader( "Pickup", "Pickup items properties", PROP_TYPE_HEADER );
    int iHeader = rPropList.PushPath( "Pickup\\" );

    rPropList.PopPath( iHeader );

	//object info
	rPropList.PropEnumString( "Pickup", "General pickup information", PROP_TYPE_HEADER );
	rPropList.PropEnumBool	( "Pickup\\DoesItemRespawn" , "Does this item respawn?", 0 );
	rPropList.PropEnumFloat	( "Pickup\\RespawnTime", "How long after collection does it take for this item to respawn?", 0 );
    
    rPropList.PropEnumBool	( "Pickup\\IsActive" , "Is this item active (defaults to true)?", PROP_TYPE_EXPOSE );
    rPropList.PropEnumBool	( "Pickup\\HideWhileInactive" , "If this item is inactive, hide it (defaults to false)", PROP_TYPE_EXPOSE );

    rPropList.PropEnumBool	( "Pickup\\HasBeenPickedup" , "Has this item been picked up? (resets to false after respawn)", PROP_TYPE_EXPOSE | PROP_TYPE_READ_ONLY | PROP_TYPE_DONT_SHOW );

    rPropList.PropEnumEnum  ( "Pickup\\Item"  , inventory2::GetEnumString(), "The type of this pickup.", 0 );
    rPropList.PropEnumFloat ( "Pickup\\Amount", "The amount in this pickup.", 0 );

    rPropList.PropEnumExternal( "Pickup\\FxFile" ,       "Resource\0fxo",     "File of particle type" , PROP_TYPE_MUST_ENUM);
    rPropList.PropEnumExternal( "Pickup\\Audio Package", "Resource\0audiopkg","The audio package associated with this pickup object.", 0 );

    rPropList.PropEnumInt( "Pickup\\MinPlayers", "What's the min number of players this pickup will spawn for?", 0 );
    rPropList.PropEnumInt( "Pickup\\MaxPlayers", "What's the max number of players this pickup will spawn for?", 0 );

    rPropList.PropEnumBool    ( "Pickup\\Spins", "Does this pickup spin in place?", 0 );
}

bool pickup::OnProperty( prop_query& rPropQuery )
{

    if( net_proj::OnProperty( rPropQuery ) )
	{
        return true;
	}

    else if( m_Inst.OnProperty( rPropQuery ) )
	{
        SetupRigidGeom();
        return true;
	}

    else if( rPropQuery.VarFloat( "Pickup\\RespawnTime", m_RespawnTime ) )
	{
        return true;
	}

    else if( rPropQuery.VarBool( "Pickup\\Spins", m_bSpins ) )
    {
        return true;
    }
    else if( rPropQuery.VarBool( "Pickup\\IsActive", m_bIsActive ) )
    {
        return true;
    }
    else if( rPropQuery.IsVar( "Pickup\\HasBeenPickedup" ) )
    {
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarBool( m_bHasBeenPickedup );
        }

        return true;
    }
	else if( rPropQuery.VarBool( "Pickup\\HideWhileInactive", m_bHideWhileInactive ) )
	{
		return true;
	}
    else if( rPropQuery.IsVar( "Pickup\\Item" ) )
    {
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarEnum( inventory2::ItemToName( m_Item ) );
        }
        else
        {
            m_Item = (inven_item)inventory2::NameToItem( rPropQuery.GetVarEnum() );
        }

        return true;
    }

    else if( rPropQuery.VarFloat( "Pickup\\Amount", m_Amount ) )
    {
        SetupRigidGeom();
        return true;
    }

    else if( rPropQuery.VarInt( "Pickup\\MinPlayers", m_MinPlayers ) )
    {
        return true;
    }
    else if( rPropQuery.VarInt( "Pickup\\MaxPlayers", m_MaxPlayers ) )
    {
        return true;
    }

    else if( rPropQuery.IsVar( "Pickup\\FxFile" ) )
    {
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarExternal( m_hParticleEffect.getName(), RESOURCE_NAME_SIZE );
        }
        else
        {
            // Get the FileName
            const char* pString = rPropQuery.GetVarExternal();

            if( pString && pString[0] )
            {
                m_hParticleEffect.setName( pString );                

                // Load the particle effect.
                if( m_hParticleEffect.isLoaded() == false )
                    m_hParticleEffect.getPointer();
            }
        }
        return( true );
    }

    else if( rPropQuery.IsVar( "Pickup\\Audio Package" ) )
    {
        if( rPropQuery.IsRead() )
        {
            rPropQuery.SetVarExternal( m_hAudioPackage.getName() );
        }
        else
        {
            // Get the FileName
            const char* pString = rPropQuery.GetVarExternal();

            if( pString[0] )
            {
                if( std::string(pString) == "<null>" )
                {
                    m_hAudioPackage.setName( "" );
                }
                else
                {
                    m_hAudioPackage.setName( pString );                

                    // Load the audio package.
                    if( m_hAudioPackage.isLoaded() == false )
                        m_hAudioPackage.getPointer();
                }
            }
        }
        return( true );
    }
	else 
	{
	    return false;
	}
	
	return true;
}

bool pickup::ShouldHidePickup(  )
{
    if( m_bHideWhileInactive && (!m_bIsActive) )
    {
        return true;
    }

    return false;
}

void pickup::OnRender (  )
{
    RigidGeom* pRigidGeom = m_Inst.GetRigidGeom();

    if( pRigidGeom )
    {
        uint32_t Flags = (GetFlagBits() & Object::FLAG_CHECK_PLANES) ? render::CLIPPED : 0;

        // Campaign games should only render one vmesh, whereas multiplayer games
        // will have two vmeshes. The first one is the normal pickup geometry and
        // the second one is a glowy outer shell that makes the pickup easier to
        // see in a fast-paced multiplayer game.
        uint32_t VMeshMask = 0x1;

        m_Inst.SetVMeshMask( VMeshMask );


        // don't render, hidden
        if( ShouldHidePickup() )
        {
            return;
        }

        m_Inst.Render( &GetL2W(), Flags | GetRenderMode() );


    }
    else
    {

    }
}


void pickup::OnInit()
{
    // IJB net_proj::OnInit();
}


void pickup::OnActivate( bool Flag )
{    
    m_bIsActive = Flag;
}


BBox pickup::GetLocalBBox(  ) const 
{ 
    if( m_Inst.GetRigidGeom() )
    {
        BBox bbox = m_Inst.GetBBox();
        bbox.Inflate( 75.0f, 75.0f, 75.0f );
        return bbox;
    }
    else
    {
        return BBox( Vector3(-75, -75, -75), Vector3(75,75,75) );
    }
}


void pickup::OnKill(  )
{
    net_proj::OnKill();
}


void pickup::OnMove ( const Vector3& NewPos )
{
    net_proj::OnMove(NewPos);
}


void pickup::OnTransform ( const Matrix4& L2W )
{ 
    net_proj::OnTransform(L2W);
}


void pickup::OnColCheck (  )
{
    g_CollisionMgr.StartApply( GetGuid() );
    g_CollisionMgr.ApplyAABBox( GetBBox() );
    g_CollisionMgr.EndApply();
}

void pickup::OnAdvanceLogic  ( float DeltaTime )
{
#if 0       // IJB

    m_Inst.OnAdvanceLogic( DeltaTime );

    if( m_State != STATE_DESTROY )
        net_proj::OnAdvanceLogic( DeltaTime );

    // Fallen out of world?
    Vector3 Position  = GetPosition();
    BBox    WorldBBox = objectManager->GetSafeBBox();
    WorldBBox.Inflate( 500.0f, 500.0f, 500.0f );
    if( !WorldBBox.Intersect( Position ) )
    {
#ifndef X_EDITOR
        // If this is a server, simply destroy and exit now...
        if( g_NetworkMgr.IsServer() )
        {
            DESTROY_NET_OBJECT( this );
            return;        
        }            
#endif
        
        // Clamp position to world bounds
        if( Position.GetX() < WorldBBox.Min.GetX() )
            Position.GetX() = WorldBBox.Min.GetX();
        if( Position.GetX() > WorldBBox.Max.GetX() )
            Position.GetX() = WorldBBox.Max.GetX();

        if( Position.GetY() < WorldBBox.Min.GetY() )
            Position.GetY() = WorldBBox.Min.GetY();
        if( Position.GetY() > WorldBBox.Max.GetY() )
            Position.GetY() = WorldBBox.Max.GetY();

        if( Position.GetZ() < WorldBBox.Min.GetZ() )
            Position.GetZ() = WorldBBox.Min.GetZ();
        if( Position.GetZ() > WorldBBox.Max.GetZ() )
            Position.GetZ() = WorldBBox.Max.GetZ();
            
        // Update            
        OnMove( Position );            
    }


    // No local logic for clients
#ifndef X_EDITOR
    if( g_NetworkMgr.IsClient() )
        return;
#endif

    // Update the state timer
    if( m_Timer > 0.0f )
        m_Timer -= DeltaTime;

    // Run state logic
    switch( m_State )
    {
    case STATE_DECAYING:
        if( m_Timer <= 0.0f )
        {
            m_State = STATE_FADE_OUT;
            m_Timer = FADEOUT_TIME + 0.5f; // Just a little cushion for variable latency.
#ifndef X_EDITOR
            m_NetDirtyBits |= DIRTY_STATE;
#endif
        }
        break;

    case STATE_FADE_OUT:
        m_Inst.StartFade( -1, FADEOUT_TIME );

        if( m_Timer <= 0.0f )
        {
            m_State = STATE_DESTROY;
            m_Timer = 5.0f;
#ifndef X_EDITOR
            m_NetDirtyBits |= DIRTY_STATE;
#endif
        }
        break;

    case STATE_WAIT_RESPAWN:
        if( m_Timer <= 0.0f )
        {
            m_Timer = 0.0f; // TODO: CJ: Currently no time taken by the respawning process, this will change
#ifndef X_EDITOR
            if( IN_RANGE( m_MinPlayers, GameMgr.GetScore().NPlayers, m_MaxPlayers ) )
            {                   
                m_State = STATE_RESPAWNING;
                m_NetDirtyBits |= DIRTY_STATE;
            }
#else
            m_State = STATE_RESPAWNING;
#endif
        }
        break;

    case STATE_RESPAWNING:
        m_bTakeable = true;
        if( m_Timer <= 0.0f )
        {
            m_Timer = 0.0f;
            m_State = STATE_IDLE;

            // we respawned, reset picked up flag
            m_bHasBeenPickedup = false;
#ifndef X_EDITOR
            m_NetDirtyBits |= DIRTY_STATE;
#endif

            m_Inst.StartFade( 1, 1.0f );

        }
        break;

    case STATE_DESTROY:
        if( m_Timer <= 0.0f )
        {
            DESTROY_NET_OBJECT( this );
        }
        break;
    }
#endif // 0 IJB
}


void pickup::OnColNotify( Object& object )
{
    // Exit if we have been collected already
    if( (m_State != STATE_IDLE) && (m_State != STATE_DECAYING) )
        return;

    // have we been deactivated somehow?
    if( !m_bIsActive )
    {
        return;
    }

    // if the pickup is hidden, don't pick it up
    if( ShouldHidePickup() )
    {
        return;
    }

    // Add the pickup to the inventory of the colliding object
    if( object.IsKindOf( actor::GetRTTI() ) )
    {
        // Cast to actor.
        actor& Actor = actor::GetSafeType( object );

        // Can the actor accept this pickup?
        if( Actor.OnPickup( *this ) )
        {
            m_bTakeable = false;

            // someone grabbed us! (exposed property)
            m_bHasBeenPickedup = true;
/*
#ifndef X_EDITOR
            if( g_NetworkMgr.IsServer() )
#endif
            {
                #ifndef X_EDITOR
                m_PlayerIndex   = 0;
                m_NetDirtyBits |= DIRTY_ASSIGN; // So that clients know to play the sound.
                #endif
                ProcessTake( Actor );
            }
     */
        }
    }
}

void pickup::ProcessTake( actor& Actor )
{
    // Play sound 2D for local players, 3D for others, only local players in the editor
/* IJB
    if( g_NetworkMgr.IsLocal( Actor.net_GetSlot() ) )
        g_AudioMgr.Play( GetSound() );
    else
        g_AudioMgr.PlayVolumeClipped( GetSound(), GetPosition(), GetZone1(), true );
*/

    if( m_Item == INVEN_GRENADE_FRAG )
    {
        for( int i = 0; i < GetAmount(); i++ )
        {
            if( Actor.net_GetSlot() != 0 )
            {
                Actor.AddItemToInventory2( INVEN_GRENADE_FRAG );
            }
        }
    }

    if( m_Item == INVEN_GRENADE_JBEAN )
    {
        for( int i = 0; i < GetAmount(); i++ )
        {
            if( Actor.net_GetSlot() != 0 )
            {
                Actor.AddItemToInventory2( INVEN_GRENADE_JBEAN );
            }
        }
    }

    // If we're supposed to respawn after a certain amount of time setup for respawn
    if( m_RespawnTime > 0.0f )
    {
        // Setup to respawn
        m_State = STATE_WAIT_RESPAWN;
        m_Timer = m_RespawnTime;
        #ifndef X_EDITOR
        m_NetDirtyBits |= DIRTY_STATE;
        #endif

        // Hide the pickup
        m_Inst.StartFade( -1, FADEOUT_TIME );

    }
    // Otherwise destroy this pickup
    else
    {
        m_State = STATE_FADE_OUT;
        m_Timer = FADEOUT_TIME + 0.5f;

        #ifndef X_EDITOR
        m_NetDirtyBits |= DIRTY_STATE;
        #endif

    }
}


void pickup::SetupRigidGeom( const char* pGeomName /* = nullptr */ )
{
    if( pGeomName )
    {
        m_Inst.SetUpRigidGeom( pGeomName );
    }
}
    

void pickup::PlayerRequest( int PlayerIndex )
{
/* IJB
    #ifndef X_EDITOR
    assert( g_NetworkMgr.IsClient() );

    m_PlayerIndex   = PlayerIndex;
    m_NetDirtyBits |= DIRTY_REQUEST;
    #endif
*/
}

const char* pickup::GetSound()
{
    const char* pSoundName;

    switch( m_Item )
    {
    // TODO: Add additional sounds here.
    case INVEN_HEALTH:
        pSoundName = "HealthPickup";
        break;
    default:
        pSoundName = "HealthPickup";
        break;
    }

    return pSoundName;
}

