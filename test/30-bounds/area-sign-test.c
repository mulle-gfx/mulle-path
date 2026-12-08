/*
 * Regression test: signed area must be preserved for open subpaths and
 * _CGPathFixWindingDirections must rewind solid subpaths.
 */

#include <mulle-path/mulle-path.h>
#include <math.h>
#include <stdio.h>

static void   report( char *name, int ok)
{
   mulle_printf( "%s: %s\n", name, ok ? "PASS" : "FAIL");
}

int   main( int argc, char *argv[])
{
   CGPath   *path;
   float     area;

   /* Open counter-clockwise triangle. */
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 100.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 0.0f));

   area = CGPathCalculateArea( path);
   report( "open-ccw-area-negative", area < 0.0f);
   report( "open-ccw-is-counterclockwise", CGPathIsCounterClockwise( path));
   CGPathDestroy( path);

   /* Closed counter-clockwise triangle is marked solid by default and must
    * be rewound to clockwise by _CGPathFixWindingDirections.
    */
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 100.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 0.0f));
   CGPathCloseSubpath( path);

   report( "closed-ccw-starts-negative", CGPathCalculateArea( path) < 0.0f);

   _CGPathFixWindingDirections( path);

   report( "fix-rewinds-solid-to-clockwise", CGPathCalculateArea( path) > 0.0f);
   CGPathDestroy( path);

   /* A hole that is already counter-clockwise must not be rewound again. */
   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 50.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 50.0f));
   CGPathCloseSubpath( path);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);

   report( "hole-starts-negative", CGPathCalculateArea( path) < 0.0f);

   _CGPathFixWindingDirections( path);

   report( "fix-leaves-hole-counterclockwise", CGPathCalculateArea( path) < 0.0f);
   CGPathDestroy( path);

   return( 0);
}
