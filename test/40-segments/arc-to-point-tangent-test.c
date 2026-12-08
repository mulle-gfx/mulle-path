/*
 * Regression test: CGPathAddArcToPoint must create an arc tangent to the
 * line into control1 and the line from control1 to point.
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
   CGPath    *path;
   CGPoint    hit;

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddArcToPoint( path, CGPointMake( 10.0f, 0.0f),
                              CGPointMake( 10.0f, 10.0f),
                              5.0f);

   hit = CGPathNearestStrokePoint( path, CGPointMake( 5.0f, 0.0f), 0.5f);
   report( "arc-to-point-tangent-start", ! isnan( hit.x));

   hit = CGPathNearestStrokePoint( path, CGPointMake( 15.0f, 0.0f), 0.5f);
   report( "arc-to-point-not-at-offset", isnan( hit.x));

   CGPathDestroy( path);

   return( 0);
}
