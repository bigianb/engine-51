#pragma once

#include "navTypes.h"
#include "../Guid.h"
#include "ngConnection2.h"

class ng_node2;

//////////////////////////////////////////////////////////////////////////////
//
// nav_map.hpp
//
//      nav_map holds all of the nav data.  There are 5 significant chunks of 
//      data it creates, they are:
//
//          node data
//          connection data
//          nodes
//          connections
//          connection index          
//
//      The node data and connecction data are what is loaded from binary file
//      dumped by the editor.  They contain only the permanent data for the
//      map.  The nodes and connections are the object wrappers that make use
//      of that data and after the data is loaded, the data for each node and
//      connection is associated with an node or connection object.  The nodes
//      and connections hold the temporary data that is used for searches and
//      values that can be calculated at load time.
//
//      The connection index is used to store the connections used by they nodes.
//      Instead of allocating a fixed size array in each node and limiting
//      the number of connections they can have and also wasting memory and
//      bloating file size when they use fewer than the fixed array size,
//      a single array of indexes is created.  The nodes then hold a u16 that
//      is the starting point of it's connection indices an then a uint8_t for the
//      count.  This lets the nodes point to up to 255 connections with only
//      3 bytes of overhead and the connection list wastes no space and does
//      not have to do a dynamic allocation per node.
//
//      The only limits to the system currently are memory, no more than
//      32k conections, and no more than 255 connections per node.
//
//      Each node uses up 19 bytes, each connection 12 bytes + 4 for connection
//      indexing.  That is the on disk version, the in memory version works
//      out to 27 bytes per node and 28 bytes per connection.
//
//      CDS- 2/19
//      Added concept of grids.  A grid is a set of nodes and connections that
//      are all connected.  This allows you to immediately look at 2 nodes and
//      tell if a path can be found from one to the other.


class nav_map 
{
public:

    enum ClipPlanes
    {
        CLIP_LEFT = 0,
        CLIP_RIGHT,
        CLIP_TOP,
        CLIP_BOTTOM,
        CLIP_MAX
    };
    
                                nav_map( void );
    virtual                     ~nav_map();
    virtual void                Reset( void );

    virtual void                Init   ( int nConnections, 
                                         int nRequiredOverlaps, 
                                         int nRequiredOverlapInfos, 
                                         int nRequiredOverlapVerts );
    virtual void                SetData( void );
    //=========================================================================
    //
    //  Navigation functions
    //
    //=========================================================================
            bool               DoOverlap                   ( nav_connection_slot_id A,             // IN
                                                              nav_connection_slot_id B,             // IN
                                                              nav_node_slot_id*      pOverlap );    // OUT (optional)
    virtual nav_node_slot_id    GetNearestNode              ( const Vector3 &thisPoint );
            Vector3             GetNearestPointOnConnection ( nav_connection_slot_id iConnection, const Vector3& vPointToCheck );
            void                GetPointOfIntersection      ( const Vector3& vLineStartPoint, const Vector3& vLineEndPoint, const Vector3& vTestPoint, Vector3& vIntersectionPoint );
    virtual nav_node_slot_id    GetNearestWithIgnore        ( const Vector3& Position, nav_node_slot_id* pNavNodes, int nNodes );
            bool               IsPointInGrid               ( const Vector3& Point, uint8_t Grid );
            bool               IsPointInMap                ( const Vector3& Point );            

    virtual nav_connection_slot_id  GetNearestConnection    ( const Vector3 &thisPoint );
            nav_connection_slot_id  GetNearestConnectionInGrid ( const Vector3 &thisPoint, uint8_t withGridID );
            nav_connection_slot_id  GetNearestConnectionNoZoneCheck( const Vector3 &thisPoint );
            bool                   GetConnectionContainingPoint  ( nav_connection_slot_id& connectionList, const Vector3& testPoint );
            
            bool               GetClosestPointInOverlap            ( nav_connection_slot_id SrcSlot,       // IN
                                                                      nav_connection_slot_id DestSlot,      // IN
                                                                      const Vector3&         thisPoint,     // IN
                                                                      const Vector3&         destPoint,     // IN
                                                                      float                    characterWidth,// IN
                                                                      Vector3&               ClosestPoint );// OUT

            Vector3             GetNearestPointInNavMap     ( const Vector3& thisPoint );
            Vector3             GetInfoForNearestPointInNavmap  ( const Vector3&          thisPoint,
                                                                  nav_connection_slot_id& ClosestConnection,
                                                                  nav_node_slot_id&       ClosestNode );

            void                ClipConnections         ( Vector3* pDstPos, const Vector3* pSrcPos, int& NDstVerts, int NSrcVerts, float* pClipEdgeValues );
            Vector3             GetClosestPointToLine   ( overlap_vert* pVerts, int nVerts, const Vector3& vPos, const Vector3& vEnd );

            nav_node_slot_id    FindOverlapAtDistanceFromPoint( float desiredDistance, const Vector3& fleeFromLocation, const Vector3& startLocation, nav_connection_slot_id startConnection );
            
            void                ClipLine                ( ng_connection2& Con, Vector3& LineStart, Vector3& LineEnd );
            
            bool               DoesStraightPathExist   ( path_find_struct& PathFindStruct );
            
            Vector3             GetBestGuessDestination ( nav_connection_slot_id StartConnectionSlotID,
                                                          nav_connection_slot_id EndConnectionSlotID,
                                                          const Vector3&         StartPosition,
                                                          const Vector3&         FinalDestination );
            
            nav_connection_slot_id GetNearestConnectionInGrid( nav_connection_slot_id KnownConnection,  // IN: This connectin's grid is the limit for the search 
                                                               const Vector3&         Point );          // IN: Target point
                                                          

            uint8_t      GetConnectionGridID( nav_connection_slot_id iConnection );


    //=========================================================================
    //
    //  Nav manipulation
    //
    //=========================================================================
            void        SetConnectionStatus     ( guid ConnectionGuid, bool bOnOff );
            bool       GetConnectionStatus     ( guid ConnectionGuid );

/* IJB
    //=========================================================================
    //
    //  File reading/writing 
    //
    //=========================================================================
    virtual void                Load ( X_FILE *filePointer );
    virtual void                Load ( const char* fileName );

    
    //=========================================================================
    //
    //  Save game functions
    //
    //=========================================================================
    void                        StoreDynamicData        ( bitstream& BitStream );
    void                        RestoreDynamicData      ( bitstream& BitStream );
    void                        DumpDynamicData         ( bitstream& BitStream );
*/

    //=========================================================================
    //
    //  Data access functions
    //
    //=========================================================================
    
    inline overlap_data*                    GetOverlapDataPtr       ( void );
    inline connection2_data*                GetConnectionDataPtr    ( void );
    inline connection2_connectivity_data*   GetConnectivityDataPtr  ( void );
    inline overlap_vert*                    GetOverlapVertDataPtr   ( void );   
    
    virtual connection2_data&               GetConnectionData       ( int iConnection   );
    virtual overlap_data&                   GetOverlapData          ( int iOverlap      );
    virtual connection2_connectivity_data&  GetConnectivityData     ( int iConnectivity );
    
    inline void                             AddConnectionGuid       ( guid  Guid,
                                                                      int   iConnection );

    inline int                  GetNodeCount        ( void );
    inline int                  GetConnectionCount  ( void );    

    virtual ng_connection2&     GetConnectionByID   ( nav_connection_slot_id iConnectoin );
    virtual ng_node2&           GetNodeByID         ( nav_node_slot_id       iNode       );

    virtual const overlap_vert& GetOverlapVert      ( int iVert ) const;

            void                RenderNavigationSpine( void );
            void                RenderConnectionsBright( void );


public:
    static bool   s_bDebugNavigation;

protected:
    //=======================================================================
    //
    overlap_data*                   m_pOverlapData;         // This stores the information about an overlap (connection id, centroid, index to first vert)
    int                             m_nOverlapData;

    connection2_connectivity_data*  m_pConnectivityData;    // This stores information about an overlap belonging to a connection
    int                             m_nConnectivityData;    // (1 for every overlap a connection has) * nConnections
    
    connection2_data*               m_pConnectionData;      // This stores data for connections (1 per connection)
    int                             m_nConnectionData;

    connection_lookup_box*          m_pLookupBox;           // This stores the lookup boxes for fast queries
    int                             m_nLookupBoxes;
    int*                            m_pLookupIndex;         // This stores the lookup indices for fast queries
    int                             m_nLookupIndices;

    overlap_vert*                   m_pOverlapVerts;        // This is the array of verts where overlap hulls are stored
    int                             m_nOverlapVerts;        // (the overlap_data's m_iFirstOverlapPt refers to this array)

    GuidLookup                     m_GuidLookup;           // Maps GUIDs to indices into m_pConnection
    //
    //=======================================================================

    ng_node2*               m_pNode;            // Size = m_nOverlapData
    ng_connection2*         m_pConnection;      // Size = m_nConnectionData

    //=======================================================================
    //  NAV CONNECTION CACHE
    //  - for speeding up GetNearest... queries
    //=======================================================================
protected:
            void        AddToConnectionCache( nav_connection_slot_id NewID );
            void        OptimizeConnectionCache( int iEntry );

    nav_connection_slot_id          m_RecentConnections[ CONNECTION_QUERY_CACHE_SIZE ];
    uint8_t                              m_iNextRecentConnection;                                // Next to be written to
    int                             m_RecentCacheHits;
    int                             m_RecentCacheMisses;

    //=======================================================================
    //  Clip line data
    //=======================================================================
    nav_connection_slot_id  m_ClipLineConnections[ MAX_CLIP_LINE_CONNECTIONS ];
    int                     m_nClipLineConnections;        
};

extern nav_map g_NavMap;

//===========================================================================
//  Inline functions
//===========================================================================

inline 
overlap_data* nav_map::GetOverlapDataPtr( void )
{
    return m_pOverlapData;
}

//===========================================================================

inline 
connection2_data* nav_map::GetConnectionDataPtr( void )
{
    return m_pConnectionData;
}

//===========================================================================

inline 
connection2_connectivity_data* nav_map::GetConnectivityDataPtr( void )
{
    return m_pConnectivityData;
}

//===========================================================================

inline 
overlap_vert* nav_map::GetOverlapVertDataPtr( void )
{
    return m_pOverlapVerts;
}

//===========================================================================

inline 
int nav_map::GetNodeCount( void )
{
    return m_nOverlapData;
}

//===========================================================================

inline 
int nav_map::GetConnectionCount( void )
{
    return m_nConnectionData;
}

//===========================================================================

inline 
void nav_map::AddConnectionGuid( guid Guid, int iConnection )
{
    assert( (iConnection >= 0) && (iConnection < m_nConnectionData));

    m_GuidLookup.Add( Guid, iConnection );

}
