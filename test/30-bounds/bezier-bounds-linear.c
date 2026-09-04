//
// bezier-bounds-linear.c
//
// Tests bounding box calculation for a cubic bezier that hits the
// linear-case branch in _addBezierBounds (when the cubic Y coefficient
// is zero, falling through to the linear t = -c/b solution).
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>


int   main( void)
{
   CGPath  *path;
   CGRect   bbox;

   // p0=(0,0), p1=(0,6), p2=(100,4), p3=(10,-6)
   // Y cubic coefficient a_y = 3*(p3.y - 3*p2.y + 3*p1.y - p0.y) = 0
   // so the linear branch fires with t = 0.375.
   // Correct Y at t=0.375 ≈ 3.38 (actual curve maximum).
   // X extends to ~47.56 due to the wide control point.

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddCurveToPoint( path,
                          CGPointMake( 0.0f, 6.0f),
                          CGPointMake( 100.0f, 4.0f),
                          CGPointMake( 10.0f, -6.0f));

   bbox = CGPathGetBounds( path);

   mulle_printf("origin=(%.2f, %.2f) size=(%.2f, %.2f)\n",
                bbox.origin.x, bbox.origin.y, bbox.size.width, bbox.size.height);

   CGPathDestroy( path);
   return( 0);
}
