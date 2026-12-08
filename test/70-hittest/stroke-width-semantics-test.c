/*
 * Regression test: the third argument of CGPathNearestStrokePoint is a
 * stroke width, so the tolerance is half of it on either side.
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
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 0.0f));

   hit = CGPathNearestStrokePoint( path, CGPointMake( 5.0f, 0.25f), 1.0f);
   report( "stroke-width-inside-hit", ! isnan( hit.x));

   hit = CGPathNearestStrokePoint( path, CGPointMake( 5.0f, 0.75f), 1.0f);
   report( "stroke-width-outside-miss", isnan( hit.x));

   CGPathDestroy( path);

   return( 0);
}
