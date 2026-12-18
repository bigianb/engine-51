#include "MathMisc.h"


bool x_IntersectLineSegLineSeg( const Vector3& StartA, const Vector3& EndA,    // IN
                                 const Vector3& StartB, const Vector3& EndB,    // IN
                                       Vector3& ISectPt,                        // OUT
                                       float&     TA,                             // OUT optional
                                       float&     TB )                            // OUT optional
{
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

    float denom = (EndA.GetX()-StartA.GetX())*(EndB.GetZ()-StartB.GetZ())-
                (EndA.GetZ()-StartA.GetZ())*(EndB.GetX()-StartB.GetX());
    
    // if denom == 0, lines are parallel
    if (denom != 0)
    {
        // Not parallel
        float numA = (StartA.GetZ()-StartB.GetZ())*(EndB.GetX()-StartB.GetX())-
                   (StartA.GetX()-StartB.GetX())*(EndB.GetZ()-StartB.GetZ());
        float numB = (StartA.GetZ()-StartB.GetZ())*(EndA.GetX()-StartA.GetX())-
                   (StartA.GetX()-StartB.GetX())*(EndA.GetZ()-StartA.GetZ());

        if (fabs(numA) < 0.0001f )
        {
            //lines are coincident, so let's just return a point on the line
            ISectPt = StartA;

            TA = 0;
            TB = 0;

            return true;
        }

        float rA = numA / denom;
        float rB = numB / denom;

        if ((rA>=0) && (rA<=1) && (rB>=0) && (rB<=1))
        {
            // We have an intersection
            Vector3 Pt = EndA-StartA;
            Pt.Scale( rA );
            Pt += StartA;

            ISectPt = Pt;

            TA = rA;
            TB = rB;

            return true;
        }
    }

    TA = 0;
    TB = 0;

    return false;
}

//==============================================================================

bool x_IntersectLineSegLineSeg( const Vector3& StartA, const Vector3& EndA,    // IN
                                 const Vector3& StartB, const Vector3& EndB,    // IN
                                       Vector3& ISectPt )                        // OUT
{
    float T1,T2;  // unused
    return x_IntersectLineSegLineSeg( StartA, EndA, StartB, EndB, ISectPt, T1, T2 );
}

//==============================================================================

void x_ClosestPtsOnLineSegs( const Vector3& StartA, const Vector3& EndA,    // IN
                             const Vector3& StartB, const Vector3& EndB,    // IN
                                   Vector3& PtOnA,                          // OUT
                                   Vector3& PtOnB,                          // OUT
                                   float&     TA,                             // OUT
                                   float&     TB                          )   // OUT
{
    Vector3  u = EndA - StartA;
    Vector3  v = EndB - StartB;
    Vector3  w = StartA - StartB;
    float      a = u.Dot(u);        // always >= 0
    float      b = u.Dot(v);
    float      c = v.Dot(v);        // always >= 0
    float      d = u.Dot(w);
    float      e = v.Dot(w);
    float      D = a*c - b*b;       // always >= 0

    //
    // compute the line parameters of the two closest points
    //
    if( D < 0.000001f ) 
    {   
        TA = 0.0f;
        TB = (b>c ? d/b : e/c);   // use the largest denominator
    }
    else 
    {
        TA = (b*e - c*d) / D;
        TB = (a*e - b*d) / D;
    }

    if( TA < 0 ) TA = 0;
    if( TA > 1 ) TA = 1;
    if( TB < 0 ) TB = 0;
    if( TB > 1 ) TB = 1;


    PtOnA = StartA + TA*u;
    PtOnB = StartB + TB*v;
}

//==============================================================================

void x_ClosestPtsOnLineSegs( const Vector3& StartA, const Vector3& EndA,    // IN
                             const Vector3& StartB, const Vector3& EndB,    // IN
                                   Vector3& PtOnA,                          // OUT
                                   Vector3& PtOnB )                         // OUT
{
    float TA,TB;

    x_ClosestPtsOnLineSegs( StartA, EndA, StartB, EndB, PtOnA, PtOnB, TA, TB );
}
