#pragma once

#include <cstdint>
#include "../math/Vector3.h"
#include "../math/BoundingBox.h"
#include <vector>

typedef uint16_t nav_connection_slot_id;
typedef uint16_t nav_node_slot_id;

#define NULL_NAV_SLOT (uint16_t)         0xffff
#define MAX_EDGES_IN_LIST           50
#define MAX_CLIP_LINE_CONNECTIONS   50
#define CONNECTION_QUERY_CACHE_SIZE             16      // size of the connection cache used by getnearest... calls

struct step_data
{
    step_data();
    void Clear(  );

    nav_connection_slot_id  m_CurrentConnection;        // Where you should be
    nav_connection_slot_id  m_DestConnection;           // Where you should go
    nav_node_slot_id        m_NodeToPassThrough;        // What you need to walk through to get there
};

//===========================================================================

struct lbox
{
    lbox();
    ~lbox();

    BBox            BBox;
    std::vector<int>     Index;
    int             iGrid;
    float             Score;
    bool           bFinished;
};

//===========================================================================

struct path_find_struct
{
    // Functions
    path_find_struct();
    
    void        Clear( void );
    
    // Data
    step_data               m_StepData[MAX_EDGES_IN_LIST];
    uint16_t                     m_nSteps;
    
    uint16_t                     m_bStartPointOnConnection : 1,
                            m_bEndPointOnConnection : 1,
                            m_bStraightPath;
                            
    nav_connection_slot_id  m_StartConnectionSlotID;    
    nav_connection_slot_id  m_EndConnectionSlotID;    
    Vector3                 m_vStartPoint;
    Vector3                 m_vEndPoint;
      
};

struct overlap_data
    {
        overlap_data()
        {
            m_Flags           = 0;
            m_iConnection[0]  = 0;
            m_iConnection[1]  = 0;            
            m_iFirstOverlapPt = 0;            

            m_Center.set(0,0,0);
        }

        Vector3     m_Center;               // centroid of overlapped region
        uint32_t         m_Flags;        
        int16_t         m_iConnection[2];       // index into an array of connection2_data indices
                                            // ->  an overlap always consumes 2 connections
        int         m_nOverlapPts;
        int         m_iFirstOverlapPt;      // index into overlap point storage               
    };

    struct overlap_vert
    {
        enum    
        {
            FLAG_OUTSIDE            = (1<<0),
        };

        overlap_vert() :
            m_Pos(0,0,0),
            m_Flags(0)
        {
        }

        Vector3p    m_Pos;
        uint32_t         m_Flags;
    };

    struct connection2_connectivity_data
    {
        connection2_connectivity_data()
        {
            m_iRemoteConnection = 0;
            m_iOverlapData      = 0;
        }
        
        uint16_t         m_iRemoteConnection;
        uint16_t         m_iOverlapData;
    };

    struct connection2_data 
    {
        connection2_data()
        {
            m_BBox.Clear();
            m_Width         = 5;
            m_Flags         = 0;
            m_nOverlaps     = 0;
            m_iFirstConnectivity = 0;            
            m_iGrid         = 255;
            m_iNextInGrid   = NULL_NAV_SLOT;
        }

        BBox        m_BBox;
        Vector3     m_StartPt;
        Vector3     m_EndPt;
        float         m_Width;
        uint32_t         m_Flags;
        int16_t         m_iFirstConnectivity;   // index into the static array of connection2_connectivity_data
        uint16_t         m_iNextInGrid;          // index of next connection in the grid       
        uint8_t          m_nOverlaps;            // number of overlaps        
        uint8_t          m_iGrid;                // Grid this connection belongs to
        
    };

    struct connection_lookup_box
    {
        BBox    m_BBox;             // BBox containing all of the connections
        int     m_iGrid;            // Grid that all connections are within
        int     m_iConnection;      // Index to first connection in main array
        int     m_nConnections;     // Number of connections
    };

    struct update_info
    {
        nav_connection_slot_id      iUpdatedConnection;     // Which connection was updated
    };
