#include "AStarNode.h"

astar_node::astar_node()
    : m_pNavConnection(nullptr)
    , m_pParentConnection(nullptr)
    , m_ParentIndex(-1)
    , m_fMovementCost(0.f)
    , m_fHeuristicEstimate(0.f)
    , m_fCostAndEstimate(0.f)
{
}

//===========================================================================

void astar_node::Initialize(ng_connection2* pCurrentConnection,
                            const Vector3&  CurrentPos,
                            ng_connection2* pPrevConnection,
                            const Vector3&  PrevPos,
                            ng_connection2* pEndConnection,
                            int             ParentIndex,
                            const Vector3&  DestPoint)
{
    //set the navigation node pointers
    m_pNavConnection = pCurrentConnection;
    m_Position = CurrentPos;
    m_pParentConnection = pPrevConnection;
    m_ParentPosition = PrevPos;
    m_ParentIndex = ParentIndex;

    //calculate the movement cost from the current node to the previous node
    CalculateMovementCost(CurrentPos);
    CalculateHeuristic(DestPoint);
    UpdateCostAndEstimate();
}

//===========================================================================

void astar_node::ResetNode()
{
    m_pNavConnection->ResetPathingFlags();
}

//===========================================================================

void astar_node::SetOpen()
{
    assert(m_pNavConnection);
    m_pNavConnection->SetOpen();
}

//===========================================================================

void astar_node::SetClosed()
{
    assert(m_pNavConnection);
    m_pNavConnection->SetClosed();
}

//===========================================================================

bool astar_node::IsOpen()
{
    assert(m_pNavConnection);
    return m_pNavConnection->IsOpen();
}

//===========================================================================

bool astar_node::IsClosed()
{
    assert(m_pNavConnection);
    return m_pNavConnection->IsClosed();
}

//===========================================================================

float astar_node::GetCostAndEstimate()
{
    return m_fCostAndEstimate;
}

//===========================================================================

void astar_node::UpdateCostAndEstimate()
{
    m_fCostAndEstimate = m_fMovementCost + m_fHeuristicEstimate;
}

//===========================================================================

void astar_node::CalculateHeuristic(const Vector3& GoalPoint)
{
    //for now, the heuristic will be the square of the distance from the current node to the goal node
    m_fHeuristicEstimate = (m_Position - GoalPoint).LengthSquared();
}

//===========================================================================

void astar_node::CalculateMovementCost(const Vector3& Position)
{
    //cost for now will be the square of the distance between the nodes.
    m_fMovementCost = (Position - m_ParentPosition).LengthSquared();
}
