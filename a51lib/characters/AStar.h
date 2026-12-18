#pragma once

#include "../navigation/ngNode2.h"
#include "../navigation/ngConnection2.h"
#include "../PriorityQueue.h"

#include "AStarNode.h"

class ObjectManager;

class astar_path_finder
{

public:
    astar_path_finder();

    //=========================================================================
    //
    // GeneratePath     -   Generates a path between two nodes.
    // AddToOpen        -   Adds a node to the open list.
    // CloseNode		-	Closes the specified node.
    // RenderPath       -   Debug for Jim. Renders the path, open, and closed nodes.
    //
    //=========================================================================

    bool GeneratePath(ObjectManager*       om,
                      ng_connection2*      pStartConnection, // IN
                      ng_connection2*      pEndConnection,   // IN
                      const Vector3&       DestPoint,        // IN
                      guid                 NPCGuid,          // IN
                      const pathing_hints& Hints,            // IN
                      int*                 PathList,         // IN
                      int                  PathCount,        // IN
                      int&                 nStepsInPath);    // OUT

    void AddToOpen(ng_connection2* pCurrentConnection,
                   const Vector3&  CurrentPos,
                   ng_connection2* pPrevConnection,
                   const Vector3&  PrevPos,
                   ng_connection2* pEndConnection,
                   int             ParentIndex,
                   float           Multiplier);

    void CloseNode(ng_node2* pNodeToClose);
    void ResetNumNodes();

protected:
    enum
    {
        MAX_OPEN_NODES = 100, //maximum number of open nodes.
        MAX_NODES = 1000,     //maximum number of nodes considered.
    };

    typedef priority_queue<nav_connection_slot_id, float, MAX_OPEN_NODES> myqueue; //priority queue typedef

protected:
    //=========================================================================
    //
    // ResetNodeList     -   Resets the counters for the node list.
    //
    //=========================================================================

    float CalculateMultiplierForConnection(const ng_connection2& Conn,
                                           const pathing_hints&  Hints);

    void ResetNodeList();
    int  CreatePath(int* PathList, int PathCount);

protected:
    guid             m_CurrentNPCGuid; //Guid of object that requested the path
    nav_node_slot_id m_GoalNodeID;     //The ID of the node that is the end of the path.
    int              m_PathIndex;      //The index of the final node in the node list. Used for tracing the path back.
    Vector3          m_DestPoint;

    myqueue    m_OpenList;            //The open list.
    astar_node m_NodeList[MAX_NODES]; //The list of all nodes considered for the path.
    int        m_NumConnections;      //Number of connections that has been considered so far.
};
