#include "AStar.h"
#include "../objectManager/ObjectManager.h"

static const float k_DefaultScale = 1.0f;

astar_path_finder::astar_path_finder()
    : m_CurrentNPCGuid(0)
    , m_GoalNodeID(NULL_NAV_SLOT)
    , m_PathIndex(-1)
    , m_NumConnections(0)
{
}

bool astar_path_finder::GeneratePath(ObjectManager*       om,
                                     ng_connection2*      pStartConnection,
                                     ng_connection2*      pEndConnection,
                                     const Vector3&       DestPoint,
                                     guid                 NPCGuid,
                                     const pathing_hints& Hints, // IN
                                     int*                 PathList,
                                     int                  PathCount,
                                     int&                 nStepsInPath)
{
    //clear the open list
    m_OpenList.Clear();

    if (NULL == pStartConnection) {
        return false;
    }

    //initialize the goal node and NPC
    m_GoalNodeID = pStartConnection->GetSlotID();
    m_CurrentNPCGuid = NPCGuid;

    Object* pObject = om->GetObjectByGuid(NPCGuid);
    assert(pObject); //,"astar_path_finder was not given a valid NPCGuid");

    Vector3 StartPos = DestPoint;
    m_DestPoint = pObject->GetPosition();

    //set up the initial node, generate the path backwards the final node is actually the beginning node.
    AddToOpen(pEndConnection, StartPos,
              NULL, StartPos,
              pStartConnection,
              -1, 1.0f);

    while (!m_OpenList.IsEmpty()) {
        //get a pointer to the node that we're analyzing
        int                   CurIndex = m_OpenList.Pop();
        astar_node&           CurrentAStarNode = m_NodeList[CurIndex];
        const ng_connection2* pCurConnection = CurrentAStarNode.m_pNavConnection;

        //if pCurrentNode is the goal, stop
        if (CurrentAStarNode.m_pNavConnection->GetSlotID() == m_GoalNodeID) {
            m_PathIndex = CurIndex;
            //pass the path back to the NPC
            if (PathList != NULL) {
                nStepsInPath = CreatePath(PathList, PathCount);
            }

            ResetNodeList();
            return true;
        }

        // Get data required to process child connections:
        Vector3 CurConCenterLine(0, 0, 0);
        bool    bOneWay = pCurConnection->IsOneWay();

        if (bOneWay) {
            CurConCenterLine = pCurConnection->GetEndPosition() - pCurConnection->GetStartPosition();
        }

        //walk through the connections to the current node.
        for (uint16_t i = 0; i < CurrentAStarNode.m_pNavConnection->GetOverlapCount(); i++) {
            nav_connection_slot_id OtherID = CurrentAStarNode.m_pNavConnection->GetOverlapRemoteConnectionID(i);
            ng_connection2&        OtherConnection = g_NavMap.GetConnectionByID(OtherID);

            //if the connected node is open or closed, don't do anything with it.
            //we will skip deactivated connections also.
            if (OtherConnection.IsClosed() || OtherConnection.IsOpen() || !OtherConnection.GetEnabled()) {
                continue;
            }

            float Multiplier = CalculateMultiplierForConnection(OtherConnection, Hints);
            if (Multiplier == 0) {
                continue;
            }

            nav_node_slot_id OtherNodeID = CurrentAStarNode.m_pNavConnection->GetOverlapNodeID(i);
            ng_node2&        OtherNode = g_NavMap.GetNodeByID(OtherNodeID);

            if (bOneWay) {
                // We dot the current connection's center line vector with
                // a vector from the current node's position to the other node's position.
                // If the dot product of the two vectors is less than or equal to zero,
                // then travelling to the other node would take us against the
                // direction of the nav connection.
                Vector3 DeltaToOtherConnection = CurrentAStarNode.m_Position - OtherNode.GetPosition();
                float   Dot = DeltaToOtherConnection.Dot(CurConCenterLine);
                if (Dot <= 0) {
                    continue;
                }
            }

            if (OtherConnection.IsOneWay() && (OtherID == m_GoalNodeID)) {
                // Same as above
                Vector3 DeltaFromCurConnection = OtherNode.GetPosition() - m_DestPoint;
                Vector3 OtherConCenterLine = OtherConnection.GetEndPosition() - OtherConnection.GetStartPosition();
                float   Dot = DeltaFromCurConnection.Dot(OtherConCenterLine);
                if (Dot <= 0 && !OtherNode.IsPointInside(m_DestPoint)) {
                    continue;
                }
            }

            //otherwise, add the connected node to our list
            AddToOpen(&OtherConnection,
                      OtherNode.GetPosition(),
                      CurrentAStarNode.m_pNavConnection,
                      CurrentAStarNode.m_Position,
                      pStartConnection,
                      CurIndex,
                      Multiplier);
        }

        CurrentAStarNode.SetClosed();
    }

    ResetNodeList();

    return false;
}

float astar_path_finder::CalculateMultiplierForConnection(const ng_connection2& Conn,
                                                          const pathing_hints&  Hints)
{
    uint32_t Flags = Conn.GetFlags();

    float Mult = 1.0f;

    // Setup default mult
    Mult = (2.0f - (Hints.Default / 128.0f)) * k_DefaultScale;

    //
    //  PROCESS JUMP FLAGS
    //
    if (Flags & ng_connection2::HINT_JUMP) {
        if (Hints.Jump == 0) {
            return 0;
        }

        float ThisMult = (2.0f - (Hints.Jump / 128.0f)) * k_DefaultScale;

        Mult = MIN(Mult, ThisMult);
    }

    //
    //  SMALL NPC
    //
    if (Flags & ng_connection2::HINT_SMALL_NPC) {
        if (Hints.SmallNPC == 0) {
            return 0;
        }

        float ThisMult = (2.0f - (Hints.SmallNPC / 128.0f)) * k_DefaultScale;

        Mult = MIN(Mult, ThisMult);
    }
    return Mult;
}

void astar_path_finder::AddToOpen(ng_connection2* pCurrentConnection, // Current connection (travelling into this)
                                  const Vector3&  CurrentPos,         // center of overlap used to get to current connection
                                  ng_connection2* pPrevConnection,    // Previous connection
                                  const Vector3&  PrevPos,            // center of overlap used to get into the previous connection
                                  ng_connection2* pEndConnection,     // Terminal connection.  When we get here we're done
                                  int             ParentIndex,
                                  float           Multiplier)
{
    assert(pCurrentConnection);
    assert(m_NumConnections < MAX_NODES);

    m_NodeList[m_NumConnections].Initialize(pCurrentConnection,
                                            CurrentPos,
                                            pPrevConnection,
                                            PrevPos,
                                            pEndConnection,
                                            ParentIndex,
                                            m_DestPoint);
    m_NodeList[m_NumConnections].SetOpen();

    //push the initial node onto the queue
    m_OpenList.Push(m_NumConnections, m_NodeList[m_NumConnections].GetCostAndEstimate() * Multiplier);
    m_NumConnections++;
}

void astar_path_finder::ResetNodeList()
{
    //reset each node in our pool.
    for (int i = 0; i < m_NumConnections; i++) {
        m_NodeList[i].ResetNode();
    }

    m_NumConnections = 0;
    m_PathIndex = -1;
}

void astar_path_finder::ResetNumNodes()
{
    m_NumConnections = 0;
    m_PathIndex = -1;
}

int astar_path_finder::CreatePath(int* PathList, int PathCount)
{
    //we only create a path when one has been found.  ie:  m_PathIndex >=0
    int CurrentPathIndex = m_PathIndex;
    int i;
    for (i = 0; i < PathCount; i++) {
        PathList[i] = -1;
    }

    assert(CurrentPathIndex >= 0);

    astar_node* pPathNode = &m_NodeList[CurrentPathIndex];

    int nSteps = 0;

    for (i = 0; i < PathCount && CurrentPathIndex >= 0; i++) {
        //store the slot ID in the path list
        PathList[i] = pPathNode->m_pNavConnection->GetSlotID();
        nSteps++;
        CurrentPathIndex = pPathNode->m_ParentIndex;

        if (CurrentPathIndex >= 0) {
            pPathNode = &m_NodeList[CurrentPathIndex];
        }
    }
    return nSteps;
}
