#include "navMap.h"
#include "ngNode2.h"
#include <cfloat>
#include "../PriorityQueue.h"
#include "../characters/Character.h"

nav_map g_NavMap;


const float k_NavYIncrease = 225.0f;
const float k_NavYDecrease = 325.0f;
bool nav_map::s_bDebugNavigation = false;

//===========================================================================

step_data::step_data()
{
    Clear();
}

//===========================================================================

void step_data::Clear()
{
    m_CurrentConnection = NULL_NAV_SLOT;
    m_DestConnection    = NULL_NAV_SLOT;
    m_NodeToPassThrough = NULL_NAV_SLOT;
}

//===========================================================================

path_find_struct::path_find_struct()
{
    m_nSteps = 0;
    m_vStartPoint.set( 0.f, 0.f, 0.f );
    m_vEndPoint = m_vStartPoint;
    m_bStartPointOnConnection = false;
    m_bEndPointOnConnection = false;
    m_bStraightPath = false;
    m_StartConnectionSlotID = NULL_NAV_SLOT;    
    m_EndConnectionSlotID = NULL_NAV_SLOT;    
}

//===========================================================================

void path_find_struct::Clear()
{
    m_nSteps = 0;
    m_vStartPoint.set( 0.f, 0.f, 0.f );
    m_vEndPoint = m_vStartPoint;
    m_bStartPointOnConnection = false;
    m_bEndPointOnConnection = false;
    m_bStraightPath = false;
    m_StartConnectionSlotID = NULL_NAV_SLOT;    
    m_EndConnectionSlotID = NULL_NAV_SLOT;    
    for ( int i = 0; i < MAX_EDGES_IN_LIST; i++ )
    {
        m_StepData[i].Clear();
    }
 
}

nav_map::nav_map()  
{
    m_pOverlapData      = nullptr;
    m_nOverlapData      = 0;

    m_pConnectivityData = nullptr;
    m_nConnectivityData = 0;

    m_pConnectionData   = nullptr;  
    m_nConnectionData   = 0;

    m_pLookupBox        = nullptr;  
    m_nLookupBoxes      = 0;
    m_pLookupIndex      = nullptr;  
    m_nLookupIndices    = 0;

    m_pOverlapVerts     = nullptr;    
    m_nOverlapVerts     = 0;    

    m_pNode             = nullptr;
    m_pConnection       = nullptr;

    m_nClipLineConnections = 0;

    Reset() ;
}

//=============================================================================
nav_map::~nav_map()
{
}


//=============================================================================
//
//  Reset
//
//      Resets the nav_map to a base state.  It also frees up all the memory
//      from the map.  
//
//=============================================================================
void nav_map::Reset()
{
    m_nOverlapData      = 0;
    m_nConnectivityData = 0 ;
    m_nConnectionData   = 0;
    m_nOverlapVerts     = 0;

    if(m_pOverlapData != nullptr )
    {
        delete [] m_pOverlapData;
        m_pOverlapData              = nullptr;
    }
    if(m_pConnectivityData != nullptr )
    {
        delete [] m_pConnectivityData;
        m_pConnectivityData              = nullptr;
    }
    if(m_pConnectionData != nullptr )
    {
        delete [] m_pConnectionData;
        m_pConnectionData              = nullptr;
    }
    if(m_pLookupBox != nullptr )
    {
        delete [] m_pLookupBox;
        m_pLookupBox              = nullptr;
    }
    if(m_pLookupIndex != nullptr )
    {
        delete [] m_pLookupIndex;
        m_pLookupIndex              = nullptr;
    }
    if(m_pOverlapVerts != nullptr )
    {
        delete [] m_pOverlapVerts;
        m_pOverlapVerts              = nullptr;
    }
    if(m_pConnection != nullptr )
    {
        delete [] m_pConnection;
        m_pConnection              = nullptr;
    }
    if(m_pNode != nullptr )
    {
        delete [] m_pNode;
        m_pNode              = nullptr;
    }

    m_GuidLookup.Clear();
    m_GuidLookup.SetCapacity( 32, true );

    int i;
    for (i=0;i<CONNECTION_QUERY_CACHE_SIZE;i++)
    {
        m_RecentConnections[ i ] = NULL_NAV_SLOT;
    }
    m_iNextRecentConnection = 0;
    m_RecentCacheHits       = 0;
    m_RecentCacheMisses     = 0;
    m_nClipLineConnections  = 0;
}

//=============================================================================
//
//  Init
//
//      Prepares the map to have data loaded into it
//
//
//=============================================================================
void nav_map::Init ( int nConnections, 
                     int nRequiredOverlaps, 
                     int nRequiredOverlapInfos, 
                     int nRequiredOverlapVerts )
{
    int i;

    m_pOverlapData      = new overlap_data[ nRequiredOverlaps ];
    m_nOverlapData      = nRequiredOverlaps;

    m_pConnectivityData = new connection2_connectivity_data[ nRequiredOverlaps*2 ];
    m_nConnectivityData = nRequiredOverlaps*2;

    m_pConnectionData   = new connection2_data[ nConnections ];
    m_nConnectionData   = nConnections;

    m_pOverlapVerts     = new overlap_vert[ nRequiredOverlapVerts ];
    m_nOverlapVerts     = nRequiredOverlapVerts;

    assert( m_pOverlapData );
    assert( m_pConnectivityData );
    assert( m_pConnectionData );
    assert( m_pOverlapVerts );

    //
    // Clear current lookup boxes
    //
    {
        if( m_pLookupBox )
        {
            delete[] m_pLookupBox;
            m_pLookupBox = nullptr;
        }
        m_nLookupBoxes = 0;

        if( m_pLookupIndex )
        {
            delete[] m_pLookupIndex;
            m_pLookupIndex = nullptr;
        }
        m_nLookupIndices = 0;
    }

    m_pConnection = new ng_connection2[ nConnections ];
    assert( m_pConnection );

    if (nRequiredOverlaps > 0)
    {
        m_pNode       = new ng_node2[ nRequiredOverlaps ];
        assert( m_pNode );
    }

          
    for (i=0;i<nConnections;i++)
    {
        m_pConnection[i].SetSlotID(i);
    }
    for (i=0;i<nRequiredOverlaps;i++)
    {
        m_pNode[i].SetSlotID(i);
    }
}

//=============================================================================

connection2_data& nav_map::GetConnectionData( int iConnection )
{
    assert(( iConnection >= 0) && ( iConnection < m_nConnectionData ));
    return m_pConnectionData[ iConnection ];
}

//=============================================================================

overlap_data& nav_map::GetOverlapData( int iConnection )
{
    assert(( iConnection >= 0) && ( iConnection < m_nOverlapData ));
    return m_pOverlapData[ iConnection ];
}

//=============================================================================

connection2_connectivity_data&  nav_map::GetConnectivityData( int iConnection )
{   
    assert(( iConnection >= 0) && ( iConnection < m_nConnectivityData ));
    return m_pConnectivityData[ iConnection ];
}

//=============================================================================
//
//  GetNeaestNode
//
//      Returns a pointer to the node nearest a point.
//
//      Temp version in place that checks against all nodes
//
//=============================================================================
nav_node_slot_id nav_map::GetNearestNode( const Vector3 &ThisPoint )
{
    // until we have zone info, just using the slowest version possible.
    // just walk through the nodes and check lengths
    

    float                 fBestDistSquared = FLT_MAX ;
    nav_node_slot_id    iNearest         = NULL_NAV_SLOT ;
    int                 i;

    for (i=0;i<m_nOverlapData;i++)
    {
        float thisDistance;

        thisDistance = (m_pOverlapData[ i ].m_Center - ThisPoint).LengthSquared();
        if(thisDistance < fBestDistSquared )
        {
            fBestDistSquared = thisDistance;
            iNearest = i;
        }
    }

    return iNearest;    
}

//=============================================================================
//
//  GetNeaestNode
//
//      Returns a pointer to the node nearest a point.
//
//      Temp version in place that checks against all nodes
//
//=============================================================================

//=============================================================================
//
//  GetNeaestNode
//
//      Returns a pointer to the node nearest a point.
//
//      Temp version in place that checks against all nodes
//
//=============================================================================
nav_node_slot_id nav_map::GetNearestWithIgnore(const Vector3& Position, nav_node_slot_id* pNavNodes, int nNodes )
{
    float                 fBestDistSquared = FLT_MAX;
    nav_node_slot_id    iNearest         = NULL_NAV_SLOT;
    int                 i;

    for ( i=0; i<m_nOverlapData; i++ )
    {
        float thisDistance;

        thisDistance = (m_pOverlapData[ i ].m_Center - Position).LengthSquared();

        bool bInIgnore = false ;
        if(thisDistance < fBestDistSquared )
        {
            for ( int j = 0; j < nNodes; j++ )
            {
                if ( i == pNavNodes[j] )
                {
                    bInIgnore = true;
                    break;
                }
            }

            if ( !bInIgnore )
            {
                fBestDistSquared = thisDistance;
                iNearest = i;
            }
        }
    }

    return iNearest;    
}

//===========================================================================
//
//  GetNearestConnection
//
//      Returns the nearest connection to a point.  It looks up the zone that
//      the point we want to go from is in, and then checks the connections in
//      that zone.
//
//===========================================================================
nav_connection_slot_id  nav_map::GetNearestConnection(const Vector3 &thisPoint )
{
    return GetNearestConnectionNoZoneCheck( thisPoint );
}

//===========================================================================

nav_connection_slot_id  nav_map::GetNearestConnectionNoZoneCheck( const Vector3& Point )
{
    return GetNearestConnectionInGrid( Point, 0xFF );
}

//===========================================================================

nav_connection_slot_id  nav_map::GetNearestConnectionInGrid( const Vector3& Point, uint8_t GridID )
{       
    nav_connection_slot_id Result;
    bool bInside;
    float Dist;
    
    int                     i;
    float                     BestInsideDist      = FLT_MAX;
    nav_connection_slot_id  BestInsideSlotID    = NULL_NAV_SLOT;
    float                     BestOutsideDist     = FLT_MAX;
    nav_connection_slot_id  BestOutsideSlotID   = NULL_NAV_SLOT;
    float                     BestDist            = FLT_MAX;
    int                     BestCacheI          = 0;

    // Check the cache to see if the point is inside one of those connections
    for (i=0;i<CONNECTION_QUERY_CACHE_SIZE;i++)
    {
        if (m_RecentConnections[i] != NULL_NAV_SLOT)
        {
            ng_connection2& Conn = GetConnectionByID( m_RecentConnections[i] );
            if( ((GridID==0xFF)||(Conn.GetGridID()==GridID))&&
                Conn.GetEnabled() && 
                Conn.IsPointInConnection(Point,0) )
            {
                m_RecentCacheHits++;

                // Compute dist from center of connection
                Vector3 Center  = 0.5f * ( Conn.GetStartPosition() + Conn.GetEndPosition() );
                float     CurDist = ( Point - Center ).LengthSquared();

                // Best so far?
                if( CurDist < BestInsideDist )
                {
                    // Keep
                    BestCacheI = i;
                    BestInsideDist   = CurDist;
                    BestInsideSlotID = m_RecentConnections[i];
                    BestDist = BestInsideDist;
                    bInside = true;
                    Dist = CurDist;
                }
            }
        }
    }

    // Loop through connections and find anything closer
    if( BestInsideSlotID!=NULL_NAV_SLOT )
    {
        OptimizeConnectionCache(BestCacheI);
    }
    else
    for( i=0; i<m_nLookupBoxes; i++ )
    {
        connection_lookup_box& LB = m_pLookupBox[i];
        if( (GridID==0xFF) || (LB.m_iGrid == GridID) )
        {
            float ExternalSquaredDist = 0;
            bool bPointInBBox = LB.m_BBox.Intersect(Point);
            if( bPointInBBox==false )
            {
                // Check if external distance to bbox makes closer point possible.
                Vector3 ClosestPtOnBBox = Point;
                ClosestPtOnBBox.x = std::max( ClosestPtOnBBox.x, LB.m_BBox.min.x );
                ClosestPtOnBBox.y = std::max( ClosestPtOnBBox.y, LB.m_BBox.min.y );
                ClosestPtOnBBox.z = std::max( ClosestPtOnBBox.z, LB.m_BBox.min.z );
                ClosestPtOnBBox.x = std::min( ClosestPtOnBBox.x, LB.m_BBox.max.x );
                ClosestPtOnBBox.y = std::min( ClosestPtOnBBox.y, LB.m_BBox.max.y );
                ClosestPtOnBBox.z = std::min( ClosestPtOnBBox.z, LB.m_BBox.max.z );
                ExternalSquaredDist = (ClosestPtOnBBox - Point).LengthSquared();
            }

            // If we are too far from the bbox then skip everything in the bbox
            if( (ExternalSquaredDist <= BestDist) && (bPointInBBox || (BestInsideSlotID == NULL_NAV_SLOT)) )
            {

                // Loop through connections in box
                int* pConnI = &m_pLookupIndex[LB.m_iConnection];
                int j;
                for( j=0; j<LB.m_nConnections; j++ )
                {
                    // Get the connection.
                    int ConnI = pConnI[j];
                    ng_connection2& Conn = GetConnectionByID(ConnI);
    
                    // Inside connection?
                    if( bPointInBBox && 
                        Conn.GetEnabled() && 
                        Conn.IsPointInConnection( Point, 0 ) )
                    {
                        // Compute dist from center of connection
                        Vector3 Center = 0.5f * ( Conn.GetStartPosition() + Conn.GetEndPosition() );
                        float     CurDist   = ( Point - Center ).LengthSquared();

                        // Closest inside so far?
                        if( CurDist < BestInsideDist )
                        {
                            // Record
                            BestInsideDist   = CurDist;
                            BestInsideSlotID = ConnI;
                            BestDist         = BestInsideDist;
                        }
                    }
                    else if( BestInsideSlotID == NULL_NAV_SLOT &&
                             Conn.GetEnabled() )
                    {
                        // Get distance from connection
                        Vector3 PointOnConnection = GetNearestPointOnConnection( ConnI, Point );
                        float     CurDist           = ( Point - PointOnConnection ).LengthSquared();
                    
                        // Closest outside so far?
                        if( CurDist < BestOutsideDist )
                        {
                            // Record
                            BestOutsideDist   = CurDist;
                            BestOutsideSlotID = ConnI;
                            BestDist = BestOutsideDist;
                        }
                    }
                }
            }
        }
    }

    if( BestInsideSlotID != NULL_NAV_SLOT )
    {
        Result  = BestInsideSlotID;
        AddToConnectionCache( Result );
        bInside = true;
        Dist    = BestInsideDist;
    }
    else
    {
        Result  = BestOutsideSlotID;
        bInside = false;
        Dist    = BestOutsideDist;
    }
 
    return Result;
}

//===========================================================================

bool nav_map::GetConnectionContainingPoint( nav_connection_slot_id& connectionList, const Vector3& testPoint )
{
    //
    // Faster version using lookup boxes
    //
    bool Result=false;
    nav_connection_slot_id ConnectionSlot=0xFFFF;
    int  i;

    // Start running through the bboxes looking for the first one that contains
    // the point
    int iFirstBBox;
    for( iFirstBBox=0; iFirstBBox<m_nLookupBoxes; iFirstBBox++ )
    if( m_pLookupBox[iFirstBBox ].m_BBox.Intersect(testPoint) )
    {
        break;
    }

    // If no bbox was found then we know it can't be found.
    if( iFirstBBox!=m_nLookupBoxes )
    {    
        // Check the cache to see if the point is inside one of those connections
        for (i=0;i<CONNECTION_QUERY_CACHE_SIZE;i++)
        {
            if (m_RecentConnections[i] != NULL_NAV_SLOT)
            {
                ng_connection2& Conn = GetConnectionByID( m_RecentConnections[i] );
                if( Conn.GetEnabled() && 
                    Conn.m_ConnectionData->m_BBox.Intersect(testPoint) &&
                    Conn.IsPointInConnection(testPoint,0) )
                {
                    m_RecentCacheHits++;                    
                    connectionList = m_RecentConnections[i];
                    ConnectionSlot = connectionList;

                    // optimize cache only after we grab the connection ID from the cache at i
                    OptimizeConnectionCache(i);
                    Result = true;
                    break;
                }
            }
        }
        
    
        if( !Result )
        {
            for( i=iFirstBBox; i<m_nLookupBoxes; i++ )
            if( m_pLookupBox[i].m_BBox.Intersect(testPoint) )
            {
                connection_lookup_box& LB = m_pLookupBox[i];
                int* pConnI = &m_pLookupIndex[LB.m_iConnection];
                int j;
                for( j=0; j<LB.m_nConnections; j++ )
                {
                    // Get the connection.
                    int ConnI = pConnI[j];
                    ng_connection2& Conn = GetConnectionByID(ConnI);
                    if( Conn.GetEnabled() && 
                        Conn.m_ConnectionData->m_BBox.Intersect(testPoint) &&
                        Conn.IsPointInConnection(testPoint) )
                    {
                        AddToConnectionCache( ConnI );
                        connectionList = ConnI;
                        ConnectionSlot = connectionList;
                        Result = true;
                        break;
                    }
                }
                if( Result )
                    break;
            }
        }
    }

    connectionList = ConnectionSlot;
    return Result;
}

void nav_map::SetData()
{
    int count;
    for(count = 0; count < m_nOverlapData; count++ )
    {
        m_pNode[ count ].Init(&(m_pOverlapData[count]), this, count );
    }

    for(count = 0; count < m_nConnectionData; count++ )
    {
        m_pConnection[ count ].Init(&(m_pConnectionData[count]), this, count);
        m_pConnection[ count ].CalculateLength();
    }
}

bool nav_map::IsPointInGrid( const Vector3& testPoint, uint8_t testGrid )
{
    // Check the cache to see if the point is inside one of those connections
    int i;
    for (i=0;i<CONNECTION_QUERY_CACHE_SIZE;i++)
    {
        if (m_RecentConnections[i] != NULL_NAV_SLOT)
        {
            ng_connection2& Conn = GetConnectionByID( m_RecentConnections[i] );
            if  (    (Conn.GetGridID() == testGrid)
                  && (Conn.GetEnabled()) )
            {
                if (Conn.IsPointInConnection( testPoint, 0 ))
                {
                    m_RecentCacheHits++;
                    return true;
                }
            }
        }
    }


    for ( i = 0; i < GetConnectionCount(); i++ )
    {
        ng_connection2& Conn = GetConnectionByID( i );

        if (!Conn.GetEnabled() || Conn.GetGridID() != testGrid )
            continue;

        if( Conn.IsPointInConnection(testPoint), 0.0f )
        {
            AddToConnectionCache( i );
            return true;
        }
    }
    return false;
}

//===========================================================================

bool nav_map::IsPointInMap( const Vector3& testPoint )
{	
    nav_connection_slot_id ConnID;
    return GetConnectionContainingPoint( ConnID, testPoint );
}

//===========================================================================

Vector3 nav_map::GetNearestPointInNavMap( const Vector3& thisPoint )
{
    nav_connection_slot_id C = GetNearestConnection( thisPoint );

    if (NULL_NAV_SLOT == C)
        return thisPoint;

    return GetNearestPointOnConnection( C, thisPoint );
}

//===========================================================================

Vector3 nav_map::GetInfoForNearestPointInNavmap  ( const Vector3&          thisPoint,
                                                nav_connection_slot_id& ClosestConnection,
                                                nav_node_slot_id&       ClosestNode )
{
    ClosestConnection = GetNearestConnection( thisPoint );
    ClosestNode = GetNearestNode( thisPoint );

    Vector3 Nearest = GetNearestPointOnConnection( ClosestConnection, thisPoint );
   
    return Nearest;
}

Vector3 nav_map::GetNearestPointOnConnection( nav_connection_slot_id iConnection, const Vector3& vPointToCheck )
{
    if (NULL_NAV_SLOT == iConnection)
        return vPointToCheck;

    // Get the connection.
    assert(iConnection<m_nConnectionData);

    connection2_data* pConnectionData = &m_pConnectionData[iConnection];

    // Here is the method used already.  Just giving back a point.
    Vector3 startPoint, endPoint;
    startPoint = pConnectionData->m_StartPt;
    endPoint   = pConnectionData->m_EndPt;

    // This will get the point of intersetion to the line between the nav nodes.
    Vector3 vIntersectionPoint = vPointToCheck.GetClosestPToLSeg( startPoint, endPoint );

    // Now we have the edge, we need to find the exact point on the edge.
    Vector3 vY(0.f, 1.f, 0.f );
    Vector3 vStartToEndDir = endPoint - startPoint;
    vStartToEndDir.Normalize();

    Vector3 vCross = vY.Cross( vStartToEndDir );
    vCross.Scale( pConnectionData->m_Width );

    // New start and end for next calulation.
    startPoint = vIntersectionPoint + vCross;
    endPoint = vIntersectionPoint - vCross;

    vIntersectionPoint = vPointToCheck.GetClosestPToLSeg( startPoint, endPoint );

    return vIntersectionPoint;
}

//===========================================================================

bool nav_map::DoOverlap( nav_connection_slot_id A, nav_connection_slot_id B, nav_node_slot_id* pNodeID )
{
    if (A == NULL_NAV_SLOT)
        return false;
    if (B == NULL_NAV_SLOT)
        return false;
    assert(A<m_nConnectionData);
    assert(B<m_nConnectionData);

    connection2_data& Data = GetConnectionData( A );

    int i;
    for (i=0;i<Data.m_nOverlaps;i++)
    {
        if (GetConnectivityData( Data.m_iFirstConnectivity + i).m_iRemoteConnection == B)
        {
            if (pNodeID)
                *pNodeID = GetConnectivityData( Data.m_iFirstConnectivity + i).m_iOverlapData;
            return true;
        }
    }
    return false;
}

//===========================================================================

bool nav_map::GetClosestPointInOverlap(   nav_connection_slot_id SrcSlot, 
                                           nav_connection_slot_id DestSlot, 
                                           const Vector3&         thisPoint, 
                                           const Vector3&         destPoint,
                                           float                    characterWidth,
                                           Vector3&               ClosestPoint )
{
    ClosestPoint = destPoint;

    nav_node_slot_id    iOverlap = NULL_NAV_SLOT;

    if (!g_NavMap.DoOverlap( SrcSlot, DestSlot, &iOverlap ))
        return false;

    if( SrcSlot == DestSlot )
    {
        return true;
    }

    if( SrcSlot == NULL_NAV_SLOT )
    {
        ClosestPoint = GetNearestPointOnConnection( DestSlot,thisPoint);
        return true;
    }  
    if( DestSlot == NULL_NAV_SLOT )
    {
        ClosestPoint = GetNearestPointOnConnection( SrcSlot,thisPoint);
        return true;
    }  
    
    // Ok, so 1) they do overlap
    //        2) neither are NULL_NAV_SLOT
    //
    
    overlap_vert*  pOverlapVerts = &(m_pOverlapVerts[ m_pOverlapData[ iOverlap ].m_iFirstOverlapPt ]);
    int                     nOverlapVerts = m_pOverlapData[ iOverlap ].m_nOverlapPts;

    // We have the clipped points in world space.  Now just run some point to line tests to find the closest one.
    ClosestPoint = GetClosestPointToLine( pOverlapVerts, nOverlapVerts, thisPoint, destPoint );

    // ok, we now need to check the point's distance to each overlap pt that is an outside point. 
    // If too close, move us towards the center.
    int c;
    for(c=0;c<nOverlapVerts;c++)
    {
        Vector3 vertToPoint = pOverlapVerts[c].m_Pos - ClosestPoint;
        if( vertToPoint.LengthSquared() <= characterWidth * characterWidth )
        {
            // we are too close to this vert, we must move away. 
            Vector3 centerToPoint = ClosestPoint - m_pOverlapData[ iOverlap ].m_Center;
            Vector3 centerToVert = pOverlapVerts[c].m_Pos - m_pOverlapData[ iOverlap ].m_Center;
            if( centerToVert.LengthSquared() <= characterWidth * characterWidth )
            {
                ClosestPoint =  m_pOverlapData[ iOverlap ].m_Center;
                break;
            }
            else
            {
                float movePointAmount = characterWidth - vertToPoint.Length();
                float lengthToCenter = centerToPoint.Length();
                lengthToCenter -= movePointAmount;
                assert( lengthToCenter > 0.0f );                    
                centerToPoint.NormalizeAndScale(lengthToCenter);
                ClosestPoint = m_pOverlapData[ iOverlap ].m_Center + centerToPoint;
            }
        }
    }
    return true;
}

//===========================================================================

Vector3 nav_map::GetClosestPointToLine( overlap_vert* pVerts, int nVerts, const Vector3& vStart, const Vector3& vEnd )
{
    if ( nVerts == 0 )
    {
        // This means that there is no intersection between the connections.  Bad news.
        assert( false );
        return vStart;
    }

    if ( nVerts == 1 )
    {
        // Only one intersection, return this point.  I don't think that this is possible.
        return pVerts[0].m_Pos;
    }

    // Now for some point to line checks.
    float     fClosestDist = FLT_MAX;
    Vector3 vClosestPoint = pVerts[0].m_Pos;

    for ( int i = 0; i < nVerts; i++ )
    {
        //float fTestDist = vPos.GetSqrtDistToLineSeg( pVerts[i], pVerts[(i+1)%nVerts] );
        Vector3 Pos = pVerts[i].m_Pos;
        float fTestDist = Pos.GetSqrtDistToLineSeg( vStart, vEnd );
        if ( fTestDist < fClosestDist )
        {
            fClosestDist = fTestDist;
            vClosestPoint = pVerts[i].m_Pos;
        }
        
        // Test for intersection
        //
        //  Ref: http://www.exaflop.org/docs/cgafaq/cga1.html 
        //         Subject 1.03
        //
        //  A     D
        //    \ /
        //     X
        //   /   \
        // C      B
        Vector3 A,B,C,D;
        A = pVerts[i].m_Pos;
        B = pVerts[(i+1)%nVerts].m_Pos;
        C = vStart;
        D = vEnd;

        float denom = (B.x-A.x)*(D.z-C.z)-(B.z-A.z)*(D.x-C.x);
            
        // if denom == 0, lines are parallel
        if (denom != 0)
        {
            // Not parallel
            float numA = (A.z-C.z)*(D.x-C.x)-(A.x-C.x)*(D.z-C.z);
            float numB = (A.z-C.z)*(B.x-A.x)-(A.x-C.x)*(B.z-A.z);

            if (fabs(numA) < 0.0001f )
            {
                //lines are coincident, so let's just return a point on the line
                vClosestPoint = pVerts[i].m_Pos;
                break;
            }

            float rA = numA / denom;
            float rB = numB / denom;

            if ((rA>=0) && (rA<=1) && (rB>=0) && (rB<=1))
            {
                // We have an intersection
                Vector3 Pt = B-A;
                Pt.Scale( rA );
                Pt += A;

                vClosestPoint = Pt;
                break;
            }
        }
    }

    return vClosestPoint;
}

//===========================================================================

struct FindConnStruct
{
    nav_connection_slot_id  connectionID;
    nav_node_slot_id        nodeID;
};

nav_node_slot_id nav_map::FindOverlapAtDistanceFromPoint(   float desiredDistance, 
                                                            const Vector3& fleeFromLocation, 
                                                            const Vector3& startLocation,
                                                            nav_connection_slot_id startConnectionID )
{    
    priority_queue<FindConnStruct, float, 64> connectionQueue;

    ng_connection2 startConnection = g_NavMap.GetConnectionByID( startConnectionID );

    FindConnStruct firstStruct;
    firstStruct.connectionID    = startConnectionID;
    firstStruct.nodeID          = NULL_NAV_SLOT;

    connectionQueue.Push( firstStruct, -1.0f );

    nav_connection_slot_id  currentConnID   = NULL_NAV_SLOT;
    nav_node_slot_id        currentNodeID   = NULL_NAV_SLOT;
    nav_node_slot_id        finalNodeID     = NULL_NAV_SLOT;   

    float                 BestScore   = 5.0f;
    nav_node_slot_id    BestNode    = NULL_NAV_SLOT;

    desiredDistance *= desiredDistance;


    while(finalNodeID == NULL_NAV_SLOT && !connectionQueue.IsEmpty() )
    {
        // get the best connection and pop it off.
        FindConnStruct currentFindConnStruct = connectionQueue.Pop();
        currentConnID = currentFindConnStruct.connectionID;
        currentNodeID = currentFindConnStruct.nodeID;
        
        ng_connection2 currentConnection = g_NavMap.GetConnectionByID( currentConnID );

        if( currentConnection.GetGridID() != startConnection.GetGridID() )
        {
            continue;
        }

        float currentNodeToTargetDist = 0.0f;
        Vector3 currentNodePos = startLocation;
        if( currentNodeID != NULL_NAV_SLOT )
        {
            ng_node2 currentNode = g_NavMap.GetNodeByID( currentNodeID );
            currentNodeToTargetDist = ( fleeFromLocation - currentNode.GetPosition() ).LengthSquared();
            currentNodePos = currentNode.GetPosition();
        }

        if (currentNodeToTargetDist >= desiredDistance)
        {
            finalNodeID = currentConnID;
            break;
        }

        int c;
        for(c=0;c<currentConnection.GetOverlapCount();c++)
        {
            nav_node_slot_id nextNodeID = currentConnection.GetOverlapNodeID( c );
            if( nextNodeID == NULL_NAV_SLOT || nextNodeID == currentNodeID )
            {
                continue;
            }
            ng_node2 nextNode = g_NavMap.GetNodeByID( nextNodeID );
            float nextNodeToTargetDistance = ( fleeFromLocation - nextNode.GetPosition()).LengthSquared();
            if( nextNodeToTargetDistance <= currentNodeToTargetDist )
            {
                continue;
            }

            float Dir,Dist;

            Vector3 ToScaryThing = fleeFromLocation - currentNodePos;
            Vector3 ToOverlap    = nextNode.GetPosition() - currentNodePos;

            ToScaryThing.Normalize();
            ToOverlap.Normalize();


            Dist = fabs( desiredDistance - nextNodeToTargetDistance ) / desiredDistance;
            Dir  = ToScaryThing.Dot(ToOverlap) / 2.0f + 0.5f;
            

            float Score = Dir + Dist;

            if (Score < BestScore)
            {
                BestScore = Score;
                BestNode  = nextNodeID;
            }


            {            
                FindConnStruct nextConnStruct;
                nextConnStruct.connectionID = nextNode.GetOtherConnectionID( currentConnID );
                nextConnStruct.nodeID = nextNodeID;
                connectionQueue.Push(nextConnStruct, Dir );
            }
        }
    }
    
    if( finalNodeID == NULL_NAV_SLOT )
    {
        finalNodeID = BestNode;
    }

    return finalNodeID;
}


//===========================================================================
// Cribbing and modifying some of Darrin's code here.
void nav_map::ClipConnections( Vector3* pDstPos, const Vector3* pSrcPos, int& NDstVerts, int NSrcVerts, float* pClipEdgeValues )
{
    Vector3 TempPos0[4+4+1];
    Vector3 TempPos1[4+4+1];

    // copy the src verts into our temp buffer and duplicate the last one
    int iVert;
    for ( iVert = 0; iVert < NSrcVerts; iVert++ )
    {
        TempPos0[iVert] = pSrcPos[iVert];
    }
    TempPos0[NSrcVerts] = pSrcPos[0];

    Vector3* pSP = TempPos0;
    Vector3* pDP = TempPos1;

    // clip the 4 edges
    for ( int Edge = 0; Edge < CLIP_MAX; Edge++ )
    {
        NDstVerts = 0;
        for ( iVert = 0; iVert < NSrcVerts; iVert++ )
        {
            bool AddVert         = false;
            bool AddIntersection = false;
            float   T = 0.0f;
            switch ( Edge )
            {
            case CLIP_LEFT:
                if ( pSP[iVert].x >= pClipEdgeValues[CLIP_LEFT] ) AddVert = true;
                if ( (( pSP[iVert].x < pClipEdgeValues[CLIP_LEFT] ) && (pSP[iVert+1].x>pClipEdgeValues[CLIP_LEFT] )) ||
                     (( pSP[iVert].x > pClipEdgeValues[CLIP_LEFT] ) && (pSP[iVert+1].x<pClipEdgeValues[CLIP_LEFT] )) )
                {
                    AddIntersection = true;
                    T = ( pClipEdgeValues[CLIP_LEFT] - pSP[iVert].x) / (pSP[iVert+1].x - pSP[iVert].x);
                }
                break;

            case CLIP_RIGHT:
                if ( pSP[iVert].x <= pClipEdgeValues[CLIP_RIGHT] ) AddVert = true;
                if (( (pSP[iVert].x>pClipEdgeValues[CLIP_RIGHT] ) && (pSP[iVert+1].x<pClipEdgeValues[CLIP_RIGHT])) ||
                   (( pSP[iVert].x<pClipEdgeValues[CLIP_RIGHT]) && (pSP[iVert+1].x>pClipEdgeValues[CLIP_RIGHT])) )
                {
                    AddIntersection = true;
                    T = (pClipEdgeValues[CLIP_RIGHT] - pSP[iVert].x) / (pSP[iVert+1].x - pSP[iVert].x);
                }
                break;

            case CLIP_TOP:
                if ( pSP[iVert].z <= pClipEdgeValues[CLIP_TOP] ) AddVert = true;
                if ( ((pSP[iVert].z>pClipEdgeValues[CLIP_TOP]) && (pSP[iVert+1].z<pClipEdgeValues[CLIP_TOP])) ||
                     ((pSP[iVert].z<pClipEdgeValues[CLIP_TOP]) && (pSP[iVert+1].z>pClipEdgeValues[CLIP_TOP])) )
                {
                    AddIntersection = true;
                    T = (pClipEdgeValues[CLIP_TOP] - pSP[iVert].z) / (pSP[iVert+1].z - pSP[iVert].z);
                }
                break;

            case CLIP_BOTTOM:
              if ( pSP[iVert].z >= pClipEdgeValues[CLIP_BOTTOM]) AddVert = true;
              if ( ((pSP[iVert].z<pClipEdgeValues[CLIP_BOTTOM]) && (pSP[iVert+1].z>pClipEdgeValues[CLIP_BOTTOM])) ||
                   ((pSP[iVert].z>pClipEdgeValues[CLIP_BOTTOM]) && (pSP[iVert+1].z<pClipEdgeValues[CLIP_BOTTOM])) )
              {
                  AddIntersection = true;
                  T = (pClipEdgeValues[CLIP_BOTTOM] - pSP[iVert].z) / (pSP[iVert+1].z - pSP[iVert].z);
              }
                break;
            }

            if ( AddVert )
            {
                pDP[NDstVerts] = pSP[iVert];
                NDstVerts++;
            }

            if ( AddIntersection )
            {
                assert( (T>=0.0f) && (T<1.0f) );
                Vector3 NewPos = pSP[iVert] + T * (pSP[iVert+1]-pSP[iVert]);
                pDP[NDstVerts] = NewPos;
                NDstVerts++;
            }
        }

        // duplicate the last vert
        pDP[NDstVerts] = pDP[0];
        
        // swap dst and src
        Vector3* Temp3 = pDP;
        pDP = pSP;
        pSP = Temp3;
        NSrcVerts = NDstVerts;

        // bail if we're completely culled
        if ( NSrcVerts == 0 )
            break;
    }

    // copy into the new array    
    for ( iVert = 0; iVert < NSrcVerts; iVert++ )
    {
        pDstPos[iVert] = pSP[iVert];
    }
}


void nav_map::GetPointOfIntersection( const Vector3& vLineStartPoint, const Vector3& vLineEndPoint, const Vector3& vPointToCheck, Vector3& vIntersectionPoint )
{
    Vector3 v = vLineEndPoint - vLineStartPoint;
    Vector3 w = vPointToCheck - vLineStartPoint;

    float c1 = w.Dot(v);
    if ( c1 <= 0 )
    {
        vIntersectionPoint = vLineStartPoint;
        return ;
    }

    float c2 = v.Dot(v);
    if ( c2 <= c1 )
    {
        vIntersectionPoint = vLineEndPoint;
        return;
    }

    float b = c1 / c2;
    vIntersectionPoint = vLineStartPoint + b * v;
    return;
}

void nav_map::ClipLine( ng_connection2& Con, Vector3& LineStart, Vector3& LineEnd )
{
    // Reached max allowed connections?
    if( m_nClipLineConnections == MAX_CLIP_LINE_CONNECTIONS )
        return;
        
    // This connection should not have been considered before!
    assert( Con.IsClosed() == false );

    // Flag that this connection has now been checked against
    Con.SetClosed();

    // Add to list
    assert( m_nClipLineConnections < MAX_CLIP_LINE_CONNECTIONS );
    m_ClipLineConnections[ m_nClipLineConnections++ ] = Con.GetSlotID();
    
    // Clipped start of line?
    if( Con.ClipLine( LineStart, LineEnd ) )
    {
        // Check all connected connections
        for( int i = 0; i < Con.GetOverlapCount(); i++ )
        {
            // Get connected connection
            ng_connection2& NextCon = GetConnectionByID( Con.GetOverlapRemoteConnectionID( i ) );
            
            // Recurse on connection if it hasn't been considered yet
            if( NextCon.IsClosed() == false )        
                ClipLine( NextCon, LineStart, LineEnd );
        }            
    }
}

//===========================================================================

bool nav_map::DoesStraightPathExist( path_find_struct& PathFindStruct )
{
    // Clear flag
    PathFindStruct.m_bStraightPath = false;

    // Must be in connections
    if(     ( PathFindStruct.m_StartConnectionSlotID == NULL_NAV_SLOT )
        || ( PathFindStruct.m_EndConnectionSlotID   == NULL_NAV_SLOT ) )
    {         
        return false;
    }

    // Lookup connections
    ng_connection2& StartCon = GetConnectionByID( PathFindStruct.m_StartConnectionSlotID );
    ng_connection2& EndCon   = GetConnectionByID( PathFindStruct.m_EndConnectionSlotID );

    // Must be inside connections
    if(     ( StartCon.IsPointInConnection( PathFindStruct.m_vStartPoint ) == false )
        ||  ( EndCon.IsPointInConnection( PathFindStruct.m_vEndPoint ) == false ) )
    {        
        return false;
    }

    // In same connection?
    if( PathFindStruct.m_StartConnectionSlotID == PathFindStruct.m_EndConnectionSlotID )
    {
        PathFindStruct.m_bStraightPath = true;
        return true;
    }

    // Is start point in end connection?  (Connections overlap, so this is entirely possible).
    if ( EndCon.IsPointInConnection( PathFindStruct.m_vStartPoint ) == true )
    {
        PathFindStruct.m_bStraightPath = true;
        return true;
    }

    // In different grids?
    if( StartCon.GetGridID() != EndCon.GetGridID() )
    {    
        return false;
    }

    // Init line
    Vector3 LineStart( PathFindStruct.m_vStartPoint );
    Vector3 LineEnd( PathFindStruct.m_vEndPoint );

    // Clear clip line connection count
    m_nClipLineConnections = 0;

    // Clip line start towards the line end
    ClipLine( StartCon, LineStart, LineEnd );

    // Clear connection closed flags that were set during recursive line clip
    bool bEndConnectionReached = false;
    for( int i = 0; i < m_nClipLineConnections; i++ )        
    {
        // Did we reach the end connection?
        if( PathFindStruct.m_EndConnectionSlotID == m_ClipLineConnections[i] )
            bEndConnectionReached = true;

        ng_connection2& Con = GetConnectionByID( m_ClipLineConnections[i] );
        Con.ResetPathingFlags();
    }

    // If end connection was reached and the line was clipped to where start and end are in 
    // the same connection then a straight path was found!
    if(     ( bEndConnectionReached )
        &&  ( EndCon.IsPointInConnection( LineStart ) ) )
    {
        PathFindStruct.m_bStraightPath = true;
        return true;
    }        
    else
    {
        return false;
    }        
}

//===========================================================================

//  With NAVMAP_ALLOW_GUESS_ADJUSTMENT_TO_ENDPOINT defined, the guess
//  will be tweaked to select the FinalDestination if the delta yaw
//  between the final dest and the remote endpoint of the end connection
//  are within a certain tolerance
//
//
//#define NAVMAP_ALLOW_GUESS_ADJUSTMENT_TO_ENDPOINT   

Vector3 nav_map::GetBestGuessDestination( nav_connection_slot_id StartConnectionSlotID,
                                          nav_connection_slot_id EndConnectionSlotID,
                                          const Vector3&         StartPosition,
                                          const Vector3&         FinalDestination
                                        )
{
    return FinalDestination;
}

//===========================================================================

ng_connection2& nav_map::GetConnectionByID( nav_connection_slot_id iConnection )
{
    assert( iConnection<m_nConnectionData );
    iConnection = MINMAX(0,iConnection,m_nConnectionData-1);
    return m_pConnection[ iConnection ];
}

//===========================================================================

ng_node2& nav_map::GetNodeByID( nav_node_slot_id iNode )
{
    assert( iNode<m_nOverlapData );
    iNode = MINMAX(0,iNode,m_nOverlapData-1);
    return m_pNode[ iNode ];
}

//===========================================================================

uint8_t nav_map::GetConnectionGridID( nav_connection_slot_id iConnection )
{
    assert( iConnection<m_nConnectionData );
    iConnection = MINMAX(0,iConnection,m_nConnectionData-1);

    return m_pConnectionData[ iConnection ].m_iGrid;
}

//===========================================================================

nav_connection_slot_id nav_map::GetNearestConnectionInGrid( nav_connection_slot_id  StartConnection, 
                                                            const Vector3&          Point )
{    
    nav_connection_slot_id Result=NULL_NAV_SLOT;
    float Dist=0;

    nav_connection_slot_id iBestConn        = NULL_NAV_SLOT;
    float                    fBestSquaredDist = 1e30f;

    if( StartConnection != NULL_NAV_SLOT )
    {
        int i;
        ng_connection2& StartConn = GetConnectionByID( StartConnection );
        int iGrid = StartConn.m_ConnectionData->m_iGrid;

        // Prime best with starting connection
        if( StartConn.GetEnabled() )
        {            
            Vector3 Pos = GetNearestPointOnConnection( StartConnection, Point );
            fBestSquaredDist = (Point-Pos).LengthSquared();
            iBestConn = StartConnection;
        }

        // Loop through remaining connections in the same grid and find anything closer
        for( i=0; i<m_nLookupBoxes; i++ )
        {
            connection_lookup_box& LB = m_pLookupBox[i];
            if( LB.m_iGrid == iGrid )
            {
                float ExternalSquaredDist = 0;
                
                // if Point does not intersect this bbox, is it even possible that a closer Connection can be found?
                // if Point DOES intersect, we will check all of this box's Connections below.
                if( LB.m_BBox.Intersect(Point)==false )
                {
                    // Check if external distance to bbox makes closer point possible.
                    Vector3 ClosestPtOnBBox = Point;
                    ClosestPtOnBBox.x = std::max( ClosestPtOnBBox.x, LB.m_BBox.min.x );
                    ClosestPtOnBBox.y = std::max( ClosestPtOnBBox.y, LB.m_BBox.min.y );
                    ClosestPtOnBBox.z = std::max( ClosestPtOnBBox.z, LB.m_BBox.min.z );
                    ClosestPtOnBBox.x = std::min( ClosestPtOnBBox.x, LB.m_BBox.max.x );
                    ClosestPtOnBBox.y = std::min( ClosestPtOnBBox.y, LB.m_BBox.max.y );
                    ClosestPtOnBBox.z = std::min( ClosestPtOnBBox.z, LB.m_BBox.max.z );
                    ExternalSquaredDist = (ClosestPtOnBBox - Point).LengthSquared();
                }

                // Loop through connections in box
                if( ExternalSquaredDist <= fBestSquaredDist )
                {
                    int* pConnI = &m_pLookupIndex[LB.m_iConnection];
                    int j;
                    for( j=0; j<LB.m_nConnections; j++ )
                    {
                        // Get the connection.
                        int ConnI = pConnI[j];

                        // no need to check StartConnection again..
                        if ( ConnI == StartConnection )
                            continue;

                        ng_connection2& Conn = GetConnectionByID(ConnI);
                        
                        if( Conn.GetEnabled() )
                        {
                            Vector3 Pos = GetNearestPointOnConnection( ConnI, Point );
                            float fDist = (Point-Pos).LengthSquared();
                            if (fDist < fBestSquaredDist)
                            {
                                fBestSquaredDist = fDist;
                                iBestConn        = ConnI;
                            }
                        }
                    }
                }
            }
        }
    }

    Result = iBestConn;
    Dist   = fBestSquaredDist;

    return Result;
}

//===========================================================================

const overlap_vert& nav_map::GetOverlapVert( int iVert ) const
{
    assert( iVert >= 0);
    assert( iVert < m_nOverlapVerts );

    return m_pOverlapVerts[ iVert ];
}

//===========================================================================

void nav_map::SetConnectionStatus( guid ConnectionGuid, bool bOnOff )
{
    int iConn = -1;

    if (!m_GuidLookup.Find( ConnectionGuid, iConn ))
        return;

    assert( iConn >= 0);
    assert( iConn <m_nConnectionData );

    if ((iConn < 0) || (iConn >= m_nConnectionData))
        return;

    ng_connection2& Conn = GetConnectionByID( iConn );

    Conn.SetEnabled( bOnOff );
    
   
    //
    //  Notify all active characters that a connection has changed status
    //
    update_info UpdateInfo;
    UpdateInfo.iUpdatedConnection = iConn;
    actor* pActor = actor::m_pFirstActive;
    while( pActor )
    {
        if (pActor->IsKindOf(character::GetRTTI() ) )
        {
            character& Char = character::GetSafeType( *pActor );       
            Char.HandleNavMapUpdate( UpdateInfo );
        }
        // move to next actor
        pActor = pActor->m_pNextActive;
    }  
}

//===========================================================================

bool nav_map::GetConnectionStatus( guid ConnectionGuid )
{
    int iConn = -1;

    if (!m_GuidLookup.Find( ConnectionGuid, iConn ))
        return false;

    assert( iConn >= 0);
    assert( iConn <m_nConnectionData );

    if ((iConn < 0) || (iConn >= m_nConnectionData))
        return false;

    ng_connection2& Conn = GetConnectionByID( iConn );

    return Conn.GetEnabled();
}

//===========================================================================

void nav_map::AddToConnectionCache( nav_connection_slot_id NewID )
{
    // Find location of connection in list
    int i;
    for( i=0; i<CONNECTION_QUERY_CACHE_SIZE; i++ )
    {
        if( m_RecentConnections[ i ] == NewID )
            break;
    }

    // If new add to end of list
    if( i==CONNECTION_QUERY_CACHE_SIZE )
    {
        i = CONNECTION_QUERY_CACHE_SIZE-1;
        m_RecentConnections[i] = NewID;
    }

    OptimizeConnectionCache( i );

    m_RecentCacheMisses++;
}

//===========================================================================

void nav_map::OptimizeConnectionCache( int iEntry )
{
    int ID = m_RecentConnections[iEntry];

    // Adjust list order
    for( int j=iEntry; j>=1; j-- )
        m_RecentConnections[j] = m_RecentConnections[j-1];

    // Put new value at top
    m_RecentConnections[0] = ID;
}

