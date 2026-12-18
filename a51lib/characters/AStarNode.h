#pragma once

#include "../navigation/ngNode2.h"

struct astar_node
{
    astar_node();

    bool IsOpen();
    bool IsClosed();

    float GetCostAndEstimate();
    void  UpdateCostAndEstimate();

    void SetOpen();
    void SetClosed();
    void ResetNode();

    float GetMovementCost();
    float GetEstimate();

    void CalculateHeuristic(const Vector3& GoalPoint);
    void CalculateMovementCost(const Vector3& Position);

    void Initialize(ng_connection2* pCurrentConnection,
                    const Vector3&  CurrentPos,
                    ng_connection2* pPrevConnection,
                    const Vector3&  PreviousPos,
                    ng_connection2* pEndConnection,
                    int             ParentIndex,
                    const Vector3&  DestPoint);

    ng_connection2* m_pNavConnection; // actual node that this aStar Node represents
    Vector3         m_Position;

    ng_connection2* m_pParentConnection; // parent of the node in the path.
    Vector3         m_ParentPosition;

    int m_ParentIndex;

    float m_fMovementCost;
    float m_fHeuristicEstimate;
    float m_fCostAndEstimate;
};
