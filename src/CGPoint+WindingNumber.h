//
//  CGPoint+WindingNumber.h
//  mulle-path
//
//  Copyright (c) 2025 Nat! - Mulle kybernetiK.
//
//  Redistribution and use in source and binary forms, with or without
//  modification, are permitted provided that the following conditions are met:
//
//  Redistributions of source code must retain the above copyright notice, this
//  list of conditions and the following disclaimer.
//
//  Redistributions in binary form must reproduce the above copyright notice,
//  this list of conditions and the following disclaimer in the documentation
//  and/or other materials provided with the distribution.
//
//  Neither the name of Mulle kybernetiK nor the names of its contributors
//  may be used to endorse or promote products derived from this software
//  without specific prior written permission.
//
//  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
//  AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
//  IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
//  ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE
//  LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
//  CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
//  SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
//  INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
//  CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
//  ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
//  POSSIBILITY OF SUCH DAMAGE.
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
