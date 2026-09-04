//
//  CGPoint+WindingNumber.h
//  mulle-path
//
//  Copyright (c) 2025 Nat! - Mulle kybernetiK.
//  All rights reserved.
//

#ifndef CGPoint_WindingNumber_h__
#define CGPoint_WindingNumber_h__

#include "include.h"

// This is part of the standard winding number algorithm, which you can find in:
//
//     "Computational Geometry: Algorithms and Applications" by de Berg, Cheong, van Kreveld, and Overmars
//     "Computational Geometry in C" by Joseph O'Rourke
//     Various ACM and IEEE papers on point-in-polygon testing
//
// When you sum all these contributions around a closed polygon, you get the total winding number, which tells you if a point is inside (non-zero winding) or outside (zero winding) the polygon.


// Basic CGPoint winding number functions - these work on individual geometric primitives
MULLE__PATH_GLOBAL
int   CGPointGetWindingNumberForLine( CGPoint point, CGPoint start, CGPoint end);
MULLE__PATH_GLOBAL
int   CGPointGetWindingNumberForBezier( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3);
MULLE__PATH_GLOBAL
int   CGPointGetWindingNumberForQuad( CGPoint point, CGPoint p0, CGPoint p1, CGPoint p2);
MULLE__PATH_GLOBAL
int   CGPointGetWindingNumberForArc( CGPoint point,
                                     CGPoint center,
                                     CGFloat radius,
                                     CGFloat startAngle,
                                     CGFloat endAngle,
                                     CARotationDirection direction);

#endif
