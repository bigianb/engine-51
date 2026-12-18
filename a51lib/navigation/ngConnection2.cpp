#include "ngConnection2.h"
#include "navMap.h"
#include "../math/MathMisc.h"

const float k_MaxYDiff = 200.0f;

ng_connection2::ng_connection2(void)
    : m_ConnectionData(NULL)
    , m_Length(-1.0f)
{
}

//==============================================================================
ng_connection2::~ng_connection2()
{
}

//==============================================================================
//
//  Init
//
//      Sets up needed connection data
//
//==============================================================================
void ng_connection2::Init(connection2_data* connectionData,
                          nav_map*                   owner,
                          nav_connection_slot_id     iSlot)
{
    assert(owner);
    assert(connectionData);
    m_Owner = owner;
    m_ConnectionData = connectionData;
    m_SlotID = iSlot;
}

//==============================================================================
//
//  Calculate Length
//
//      Gets called on connection creation to calc the length since it is used
//      heavily in the nav planning and it's somewhate expensive due to square
//      root call
//
//==============================================================================
void ng_connection2::CalculateLength()
{
    m_Length = (m_ConnectionData->m_StartPt - m_ConnectionData->m_EndPt).Length();
}

//==============================================================================
//
//  GetDistanceToPoint
//
//      Basic distance between a line and a point formula
//
//==============================================================================
float ng_connection2::GetDistanceToPoint(const Vector3& pointToCheck)
{
    Vector3 startPoint, endPoint;
    startPoint = m_ConnectionData->m_StartPt;
    endPoint = m_ConnectionData->m_EndPt;

    //  Formula I found on the web.  Probably far from optimal but it will work for
    //  now.  Replace it if it becomes a problem!

    Vector3 v = endPoint - startPoint;
    Vector3 w = pointToCheck - startPoint;

    float c1 = w.Dot(v);
    if (c1 <= 0) {
        return ((pointToCheck - startPoint).Length());
    }

    float c2 = v.Dot(v);
    if (c2 <= c1) {
        return ((pointToCheck - endPoint).Length());
    }

    float   b = c1 / c2;
    Vector3 Pb = startPoint + b * v;

    return ((pointToCheck - Pb).Length());
}

//===========================================================================

bool ng_connection2::IsPointInConnection(const Vector3& pointToCheck, float bufferAmount)
{
    Vector3 startNodePosition = m_ConnectionData->m_StartPt;
    Vector3 endNodePosition = m_ConnectionData->m_EndPt;

    // do a quick y check, then ignore the y value.
    if ((pointToCheck.y > startNodePosition.y + k_MaxYDiff && pointToCheck.y > endNodePosition.y + k_MaxYDiff) || (pointToCheck.y < startNodePosition.y - k_MaxYDiff && pointToCheck.y < endNodePosition.y - k_MaxYDiff)) {
        return false;
    }

    startNodePosition.y = 0;
    endNodePosition.y = 0;

    Vector3 Diff = Vector3(pointToCheck.GetX(), 0.0f, pointToCheck.GetZ()) - startNodePosition;
    Vector3 Dir = endNodePosition - startNodePosition;
    float   T = Diff.Dot(Dir);

    if (T > 0.0f) {
        float SqrLen = Dir.Dot(Dir);

        if (T >= SqrLen) {
            return false;
        } else {
            T /= SqrLen;
            Diff -= T * Dir;
            return Diff.Length() <= GetWidth() + bufferAmount;
        }
    }
    return false;
}

//===========================================================================

void ng_connection2::GetCorners(Vector3* pCorners)
{
    // Get the line that runs down the center of this edge.
    Vector3 Start = GetStartPosition();
    Vector3 End = GetEndPosition();

    Vector3 vLineBetween = Start - End;

    // Cross with Y
    Vector3 vY(0.f, 1.f, 0.f);
    Vector3 vPerpindicular = vLineBetween.Cross(vY);
    vPerpindicular.NormalizeAndScale(GetWidth());

    // Find the corners.
    pCorners[0] = Start + vPerpindicular;
    pCorners[1] = End + vPerpindicular;
    pCorners[2] = End - vPerpindicular;
    pCorners[3] = Start - vPerpindicular;
}

//===========================================================================

bool ng_connection2::ClipLine(Vector3& LineStart, Vector3& LineEnd)
{
    // Is start outside of connection?
    if (IsPointInConnection(LineStart, 0.0f) == false) {
        return false;
    }

    // Get corners
    Vector3 Corners[4];
    GetCorners(Corners);

    // Setup 2d line for intersection test
    Vector3 Line2dStart = LineStart;
    Vector3 Line2dEnd = LineEnd;
    Line2dStart.y = 0.0f;
    Line2dEnd.y = 0.0f;

    // Flatten for 2d check
    Corners[0].y = 0.0f;
    Corners[1].y = 0.0f;
    Corners[2].y = 0.0f;
    Corners[3].y = 0.0f;

    // Check all connection edges
    for (int i = 0; i < 4; i++) {
        // Get edge end pts
        const Vector3& EdgeStart = Corners[i];
        const Vector3& EdgeEnd = Corners[(i == 3) ? 0 : (i + 1)];

        // Does 2d edge intersect 2d line?
        Vector3 I;
        float   TA, TB;
        if (x_IntersectLineSegLineSeg(EdgeStart, EdgeEnd, Line2dStart, Line2dEnd, I, TA, TB)) {
            // Compute intersection pt in 3d
            LineStart += (LineEnd - LineStart) * TB;

            return true;
        }
    }

    // No intersection found
    return false;
}
