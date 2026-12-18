
#include "ngNode2.h"

ng_node2::ng_node2()
    : m_NodeData(nullptr)
{
}

ng_node2::~ng_node2()
{
}

void ng_node2::Init(overlap_data* nodeData, nav_map* owner, nav_node_slot_id iSlot)
{
    assert(nodeData);
    assert(owner);
    m_NodeData = nodeData;
    m_Owner = owner;
    m_SlotID = iSlot;
}

bool ng_node2::IsPointInside(const Vector3& checkPoint)
{
    int   c;
    float minVertY = GetVert(0).m_Pos.y;
    float maxVertY = GetVert(0).m_Pos.y;
    // quick Y test.
    for (c = 1; c < GetVertCount(); c++) {
        if (GetVert(c).m_Pos.y < minVertY) {
            minVertY = GetVert(c).m_Pos.y;
        } else if (GetVert(c).m_Pos.y > maxVertY) {
            maxVertY = GetVert(c).m_Pos.y;
        }
    }

    if (checkPoint.GetY() > maxVertY + 200.0f || checkPoint.GetY() < minVertY - 200.0f) {
        return false;
    }

    Vector3 vTemp = checkPoint;
    vTemp.y = 0.0f;
    for (c = 1; c < GetVertCount(); c++) {
        Vector3 firstHorizVert = GetVert(c - 1).m_Pos;
        Vector3 secondHorizVert = GetVert(c).m_Pos;
        Vector3 polyEdge = firstHorizVert - secondHorizVert;
        polyEdge = polyEdge.Cross(Vector3(0.0f, 1.0f, 0.0f));
        Vector3 toEdge = checkPoint.GetClosestVToLSeg(firstHorizVert, secondHorizVert);
        if (polyEdge.Dot(toEdge) <= 0.0f) {
            return false;
        }
    }
    return true;
}
