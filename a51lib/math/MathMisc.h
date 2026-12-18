#pragma once
#include "Vector3.h"


//==============================================================================
//  LINE/LINESEG/RAY  RELATED MATH FUNCTIONS
//
//  x_IntersectLineSegLineSeg   Calculates intersection pt between 2 line segments
//                              Returns TRUE if they intersect, otherwise FALSE.
//                          TA and TB are the parametric time values along A and B. 
//                          The test only checks for intersection on the 
//                          interval of the line segment, not the infinite line.
//
//  x_ClosestPtsOnLineSegs      Calculates closest point on two line segs to each
//                          other.
//
//==============================================================================


bool   x_IntersectLineSegLineSeg( const Vector3& StartA, const Vector3& EndA,    // IN
                                   const Vector3& StartB, const Vector3& EndB,    // IN
                                         Vector3& ISectPt                     );  // OUT

bool   x_IntersectLineSegLineSeg( const Vector3& StartA, const Vector3& EndA,    // IN
                                   const Vector3& StartB, const Vector3& EndB,    // IN
                                         Vector3& ISectPt,                        // OUT
                                         float&     TA,                             // OUT optional
                                         float&     TB                          );  // OUT optional


void    x_ClosestPtsOnLineSegs   ( const Vector3& StartA, const Vector3& EndA,    // IN
                                   const Vector3& StartB, const Vector3& EndB,    // IN
                                         Vector3& PtOnA,                          // OUT
                                         Vector3& PtOnB                       );  // OUT

void    x_ClosestPtsOnLineSegs   ( const Vector3& StartA, const Vector3& EndA,    // IN
                                   const Vector3& StartB, const Vector3& EndB,    // IN
                                         Vector3& PtOnA,                          // OUT
                                         Vector3& PtOnB,                          // OUT
                                         float&     TA,                             // OUT
                                         float&     TB                          );  // OUT

