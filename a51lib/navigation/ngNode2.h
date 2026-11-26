#pragma once

#include "navTypes.h"
#include "ngConnection2.h"
#include "navMap.h"     // needed for the inlines.

class ng_node2
{
public:
    
    enum flags
    {
        FLAG_NULL               = 0,
        FLAG_HIDING_SPOT        = BIT( 0 ),     //  Is this a designated hiding spot
        FLAG_COVER_SPOT         = BIT( 1 ),     //

        BITMASK_GAME_FLAGS      = FLAG_HIDING_SPOT | FLAG_COVER_SPOT,

        FLAG_OPEN               = BIT( 29 ),
        FLAG_CLOSED             = BIT( 30 ),
        
        FLAG_ALL                = 0xFFFFFFFF
    
    };

                                    ng_node2();
    virtual                        ~ng_node2();
    
    //=========================================================================
    //  
    //  Init    - Sets up initial data for the node.  Called after data load
    //
    //=========================================================================

    void                            Init                    ( overlap_data* pNodeData, 
                                                              nav_map*               pOwner,
                                                              nav_node_slot_id       iSlot );

    //=========================================================================
    //
    //  Inline data accessor functions, names should say it all
    //
    //=========================================================================
    inline Vector3&                 GetPosition             ( void ) const;

    inline nav_connection_slot_id   GetOtherConnectionID    ( nav_connection_slot_id firstConnection ) const;
    inline nav_connection_slot_id   GetConnectionIDByID     ( uint16_t connectionIndex ) const;
    inline ng_connection2&          GetConnectionByID       ( uint16_t connectionIndex ) const;

    inline uint32_t                      GetFlags                ( void ) const;
    inline void                     ResetGameFlags          ( void );
    
    inline uint8_t                       GetGridID               ( void ) const;
    inline void                     SetGridID               ( uint8_t thisID );
    
    inline nav_node_slot_id         GetSlotID               ( void ) const;

    inline int                          GetVertCount        ( void ) const;
    inline const overlap_vert& GetVert             ( int iVert );
    inline Vector3                  GetCenter               ( void ) const;

    inline bool                    IsVertOutside           ( int iVert );
           bool                    IsPointInside           ( const Vector3& checkPoint );

protected:

    inline void                     SetSlotID( nav_node_slot_id iSlot );

    overlap_data*          m_NodeData;     //  Pointer to the overlap data stored in the map
    nav_map*                        m_Owner;        //  Pointer to the nav map.  If map becomes a
                                                    //  singleton, make this a static to save 4 bytes
                                                    //  per node
    nav_node_slot_id                m_SlotID;       //  What is my ID

    friend class nav_map;
};


//=============================================================================
//
//  Inline functions
//
//=============================================================================
inline
Vector3&  ng_node2::GetPosition ( void ) const
{
    assert( m_NodeData );
    return m_NodeData->m_Center;

}


//=============================================================================

inline 
nav_connection_slot_id ng_node2::GetOtherConnectionID( nav_connection_slot_id firstConnection ) const
{
    assert(m_NodeData);
    if( m_NodeData->m_iConnection[0] == firstConnection )
    {
        return m_NodeData->m_iConnection[1];
    }
    else
    {
        return m_NodeData->m_iConnection[0];
    }

}

//=============================================================================
inline 
nav_connection_slot_id ng_node2::GetConnectionIDByID ( uint16_t connectionIndex ) const
{
    assert(m_NodeData);
    assert( (connectionIndex == 0) || (connectionIndex == 1));
    
    connectionIndex = MINMAX(0,connectionIndex,1);

    return m_NodeData->m_iConnection[ connectionIndex ];    
}


//=============================================================================
inline 
uint32_t ng_node2::GetFlags ( void ) const
{
    assert(m_NodeData);

    return m_NodeData->m_Flags;
}
    

//=============================================================================

inline 
ng_connection2& ng_node2::GetConnectionByID    ( uint16_t connectionIndex ) const
{
    assert(m_NodeData);   
    assert(m_Owner);

    assert( (connectionIndex == 0) || (connectionIndex == 1));
    
    connectionIndex = MINMAX(0,connectionIndex,1);

    return m_Owner->GetConnectionByID( m_NodeData->m_iConnection[ connectionIndex ] );   
}

//=============================================================================

inline 
uint8_t ng_node2::GetGridID ( void ) const
{
    assert( m_NodeData );
    assert( m_Owner );

    return (m_Owner->GetConnectionByID( m_NodeData->m_iConnection[0] ).GetGridID() );;    
}

//=============================================================================

inline 
nav_node_slot_id ng_node2::GetSlotID( void ) const
{
    return m_SlotID;
}

//=============================================================================

inline 
void ng_node2::SetSlotID( nav_node_slot_id iSlot )
{
    m_SlotID = iSlot;
}

//=============================================================================

inline
int ng_node2::GetVertCount( void ) const
{
    assert( m_NodeData );

    return m_NodeData->m_nOverlapPts;
}

//=============================================================================

inline 
const overlap_vert& ng_node2::GetVert( int iVert )
{
    assert( m_NodeData );
    assert( iVert >= 0 );
    assert( iVert < m_NodeData->m_nOverlapPts );

    return m_Owner->GetOverlapVert( m_NodeData->m_iFirstOverlapPt + iVert );
}

//=============================================================================

inline 
bool ng_node2::IsVertOutside( int iVert )
{
    assert( m_NodeData );
    assert( iVert >= 0 );
    assert( iVert < m_NodeData->m_nOverlapPts );

    return !!(m_Owner->GetOverlapVert( m_NodeData->m_iFirstOverlapPt + iVert ).m_Flags & overlap_vert::FLAG_OUTSIDE);
}

//=============================================================================

inline
Vector3 ng_node2::GetCenter( void ) const 
{
    assert( m_NodeData );
    return m_NodeData->m_Center;
}

