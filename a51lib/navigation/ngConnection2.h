#pragma once

//
//      Nav graph connection object.  Holds temp data and pointer to
//      connection data stored in the nav_map.
//

#include "navTypes.h"

class nav_map;

struct pathing_hints
{
    //  PATH TYPES:
    //  -----------

    //  The following values are used to control how favorable
    //  a given connection type is.
    //    0 = Disallow connections with this flag
    //    1 = Very poor   
    //  ...
    //
    //  128 = Normal
    //  ...
    //
    //  255 = Unbelievably optimal 
    //
    //
    //  Try not keep values close to 128.  Using 255 would make all
    //  connections of that type almost as fast as teleporting.
    //
    //  LEASHING
    //  --------
    //
    //  If LeashDist <= 0, leashing is ignored.
    //  If LeashDist >  0, construciton of a path will be terminated
    //                     as soon as a node outside the leash radius
    //                     is reached.
    //
    Vector3     LeashPt;        // World pos of leash point
    float         LeashDist;      // Distance(cm) of leash

    uint8_t          Default;
    uint8_t          Jump;
    uint8_t          SmallNPC;
    
    // Flags
    uint8_t          bUseNavMap : 1;     // Should NPC even use the nav map?

    pathing_hints()
    {
        Default  = 128;
        Jump     = 0;
        SmallNPC = 0;
        bUseNavMap = true;

        LeashPt.set(0,0,0);
        LeashDist = -1;
    };
};

#undef BIT
#define BIT(x) ( 1<<(x) )

class ng_connection2
{
public:

    enum AI_hints
    {
        HINT_NONE       = 0x00000000,
        HINT_DARK       = BIT(0),       //  Connection is mostly concealed in Darkness
        HINT_COVER      = BIT(1),       //  Path has significant cover
        HINT_WALL       = BIT(2),       //  connection is on a wall
        HINT_CEILING    = BIT(3),       //  Connection is on the ceiling
        HINT_SNEAKY     = BIT(4),       //  Connection is considered a sneaky path
        HINT_JUMP       = BIT(5),       //  Connection is a jump
        HINT_ORIENTATION_CHANGE = BIT(6),// Connection requires orientation change
        HINT_ONE_WAY    = BIT(7),
        HINT_PATROL_ROUTE= BIT(8),       //  Is this part of a patrol route

        HINT_SMALL_NPC  = BIT(9),       //  "Small" NPC Path (.5m tall max)

        HINT_DISABLED   = BIT(10),      // This connection has been shut off


        FLAG_OPEN               = BIT( 29 ),    // For pathing
        FLAG_CLOSED             = BIT( 30 ),    // For pathing

        FLAG_ALL_PATHING        = (FLAG_OPEN | FLAG_CLOSED),

        HINT_ALL        = 0xFFFFFFFF
   
    };


                                    ng_connection2(void);
    virtual                        ~ng_connection2();
    

    //=========================================================================
    //
    //  Init                - Sets the connection data on creation
    //  CalculateLenth      - Called on creation to calculate length of connection
    //  GetDistanceToPoint  - Distance from this connection to a Point
    //  
    //=========================================================================
    void                            Init                    (   connection2_data   *connectionData,
                                                                nav_map*                    owner,
                                                                nav_connection_slot_id      iSlot );
    void                            CalculateLength         ( void );
    float                             GetDistanceToPoint      ( const Vector3& pointToCheck );
    bool                           IsPointInConnection     ( const Vector3& pointToCheck, float bufferAmount = 10.0f );

    void                            GetCorners              ( Vector3* pCorners );
    bool                           ClipLine                ( Vector3& LineStart, Vector3& LineEnd );
    
    inline nav_connection_slot_id   GetSlotID               ( void ) const;
    
    //=========================================================================
    //  
    //  Inline accessor functions for data, name should say it all
    //
    //=========================================================================

    inline uint8_t                       GetOverlapCount                 ( void ) const;
    inline nav_connection_slot_id   GetOverlapRemoteConnectionID    ( int iOverlap ) const;
    inline nav_node_slot_id         GetOverlapNodeID                ( int iOverlap ) const;
     
    inline uint32_t                      GetAIHints              ( void ) const ;
  
    inline Vector3                  GetStartPosition        ( void ) const;
    inline Vector3                  GetEndPosition          ( void ) const;
    inline Vector3                  GetAnchorPosition       ( int iAnchor_0_or_1) const;

    inline float                      GetLength               ( void ) const;
    inline float                      GetWidth                ( void ) const;  

    inline uint32_t                      GetFlags                ( void ) const;

    inline uint8_t                       GetGridID               ( void ) const;

    inline void                     SetEnabled              ( bool bOnOff );
    inline bool                    GetEnabled              ( void );

    //
    //  Pathing related
    //
    inline void                     SetOpen                 ( void );
    inline void                     SetClosed               ( void );
    inline bool                    IsOpen                  ( void ) const;
    inline bool                    IsClosed                ( void ) const;
    inline void                     ResetPathingFlags       ( void );

    inline bool                    IsOneWay                ( void ) const;
    inline bool                    IsSmall                 ( void ) const;
    

protected:

    inline void                     SetSlotID               ( nav_connection_slot_id SlotID );


    connection2_data*      m_ConnectionData;   //  Pointer to the connection data for this object

    nav_map*                        m_Owner;            //  Pointer to the nav_map that contains this
                                                        //  connection.  If Map becomes singleton, make
                                                        //  this pointer a static to save 4 bytes per connection

    float                             m_Length;           //  Precalculated length
    nav_connection_slot_id          m_SlotID;           //  What is my ID
    

    friend class nav_map;
};


//=============================================================================
//
//  Inline functions
//
//=============================================================================

//=============================================================================
inline 
uint32_t ng_connection2::GetAIHints ( void ) const
{
    assert(m_ConnectionData);
    return m_ConnectionData->m_Flags ;
}

inline 
void ng_connection2::SetSlotID( nav_connection_slot_id SlotID )
{
    m_SlotID = SlotID;

}

//=============================================================================
inline 
nav_connection_slot_id ng_connection2::GetSlotID( void ) const
{
    return m_SlotID;

}

//=============================================================================
inline 
float  ng_connection2::                GetLength ( void ) const
{
    return m_Length;
}


//=============================================================================
inline 
float  ng_connection2::                GetWidth ( void ) const
{
    assert(m_ConnectionData);
    return m_ConnectionData->m_Width;
}

//=============================================================================

inline 
uint8_t ng_connection2::GetOverlapCount( void ) const
{
    assert( m_ConnectionData );
    return m_ConnectionData->m_nOverlaps;
}

//=============================================================================

inline 
nav_connection_slot_id ng_connection2::GetOverlapRemoteConnectionID( int iOverlap ) const
{
    assert( m_ConnectionData );
    assert( (iOverlap>=0) && (iOverlap<m_ConnectionData->m_nOverlaps) );
/* IJB
    connection2_connectivity_data& Connect = g_NavMap.GetConnectivityData( m_ConnectionData->m_iFirstConnectivity+iOverlap );
    return Connect.m_iRemoteConnection;
    */
   return 0;
}

//=============================================================================

inline 
nav_node_slot_id ng_connection2::GetOverlapNodeID( int iOverlap ) const
{
    assert( m_ConnectionData );
    assert( (iOverlap>=0) && (iOverlap<m_ConnectionData->m_nOverlaps) );
/* IJB
    connection2_connectivity_data& Connect = g_NavMap.GetConnectivityData( m_ConnectionData->m_iFirstConnectivity+iOverlap );
    return Connect.m_iOverlapData;
    */
   return 0;
}

//=============================================================================

inline
void ng_connection2::SetOpen( void )
{
    assert(m_ConnectionData);
    ResetPathingFlags();
    m_ConnectionData->m_Flags |=  FLAG_OPEN;
}

//=============================================================================

inline
void ng_connection2::SetClosed( void )
{
    assert(m_ConnectionData);
    ResetPathingFlags();
    m_ConnectionData->m_Flags |=  FLAG_CLOSED;
}

//=============================================================================

inline
bool ng_connection2::IsOpen( void ) const
{
    assert(m_ConnectionData);
    return !!(m_ConnectionData->m_Flags & FLAG_OPEN);
}

//=============================================================================

inline
bool ng_connection2::IsClosed( void ) const
{
    assert(m_ConnectionData);
    return !!(m_ConnectionData->m_Flags & FLAG_CLOSED);
}

//=============================================================================

inline
void ng_connection2::ResetPathingFlags( void )
{
    assert(m_ConnectionData);
    m_ConnectionData->m_Flags =  GetFlags() & (~FLAG_ALL_PATHING);
}

//=============================================================================

inline 
uint32_t ng_connection2::GetFlags ( void ) const
{
    assert(m_ConnectionData);

    return m_ConnectionData->m_Flags;
}

//============================================================================= 

inline 
Vector3 ng_connection2::GetStartPosition( void ) const
{
    assert( m_ConnectionData );
    return m_ConnectionData->m_StartPt;
}

//============================================================================= 

inline 
Vector3 ng_connection2::GetEndPosition( void ) const
{
    assert( m_ConnectionData );
    return m_ConnectionData->m_EndPt;
}

//============================================================================= 

#ifndef MINMAX
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MINMAX(a, v, b) (MAX((a), MIN((v), (b))))
#endif

inline 
Vector3 ng_connection2::GetAnchorPosition( int iAnchor_0_or_1 ) const
{
    assert( m_ConnectionData );
    iAnchor_0_or_1 = MINMAX(0,iAnchor_0_or_1,1);
    if (iAnchor_0_or_1==0)
        return m_ConnectionData->m_StartPt;
    return m_ConnectionData->m_EndPt;
}

//=============================================================================

inline 
uint8_t ng_connection2::GetGridID( void ) const
{
    assert( m_ConnectionData );
    return m_ConnectionData->m_iGrid;
}

//=============================================================================

inline 
void ng_connection2::SetEnabled( bool bOnOff )
{
    assert( m_ConnectionData );
    if (bOnOff)
        m_ConnectionData->m_Flags &= (~HINT_DISABLED);        
    else
        m_ConnectionData->m_Flags |= HINT_DISABLED;

}

//=============================================================================

inline 
bool ng_connection2::GetEnabled( void )
{
    assert( m_ConnectionData );
    return !(m_ConnectionData->m_Flags & HINT_DISABLED);
}

//=============================================================================

inline 
bool ng_connection2::IsOneWay( void ) const
{
    assert( m_ConnectionData );
    return !!(m_ConnectionData->m_Flags & ng_connection2::HINT_ONE_WAY);
}

//=============================================================================

inline 
bool ng_connection2::IsSmall( void ) const
{
    assert( m_ConnectionData );
    return !!(m_ConnectionData->m_Flags & ng_connection2::HINT_SMALL_NPC);
}

