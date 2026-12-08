/*
 * Regression test: the virtual closure of an open multi-subpath path must
 * connect to the start of the last subpath, not the first subpath.
 */

#include <mulle-path/mulle-path.h>
#include <stdio.h>

static void   report( char *name, int ok)
{
   mulle_printf( "%s: %s\n", name, ok ? "PASS" : "FAIL");
}

int   main( int argc, char *argv[])
{
   CGPath   *path;

   path = CGPathCreate( NULL);

   /* First (open) subpath, far away. */
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 20.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 21.0f));

   /* Second (open) subpath: a triangle missing its right edge. */
   CGPathMoveToPoint( path, CGPointMake( 10.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 5.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 10.0f));

   report( "virtual-closure-uses-last-subpath-start",
           CGPathContainsFillPoint( path, CGPointMake( 5.0f, 6.0f)));

   CGPathDestroy( path);

   return( 0);
}
