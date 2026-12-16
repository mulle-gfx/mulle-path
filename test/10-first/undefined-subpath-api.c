/*
 * Regression test: the declared subpath helpers must actually be defined
 * so that callers can link against them.
 */

#include <mulle-path/mulle-path.h>
#include <stdio.h>

static void   report( char *name, int ok)
{
   mulle_printf( "%s: %s\n", name, ok ? "PASS" : "FAIL");
}

int   main( int argc, char *argv[])
{
   CGPath         *path;
   unsigned int   *indices;
   unsigned int    count;
   float           area;

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 50.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 50.0f));
   CGPathCloseSubpath( path);

   area = CGPathCalculateSubpathArea( path, 0);
   report( "subpath-area-positive", area > 0.0f);

   count   = 0;
   indices = CGPathFindSubpathIndices( path, &count);
   report( "subpath-indices-count", indices != NULL && count == 1);
   // the helper allocates the array with the default allocator and hands
   // ownership to the caller
   mulle_free( indices);

   CGPathDestroy( path);

   return( 0);
}
