/*
 * Regression test: setting an existing fill style to hole must rewind the
 * geometry, just like setting hole directly after CloseSubpath does.
 */

#include <mulle-path/mulle-path.h>
#include <stdio.h>

static void   report( char *name, int ok)
{
   mulle_printf( "%s: %s\n", name, ok ? "PASS" : "FAIL");
}

static CGPath   *make_clockwise_square( void)
{
   CGPath   *path;

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 50.0f));
   CGPathAddLineToPoint( path, CGPointMake( 0.0f, 50.0f));
   CGPathCloseSubpath( path);
   return( path);
}

int   main( int argc, char *argv[])
{
   CGPath   *path;

   /* Control: hole set directly after CloseSubpath rewinds immediately. */
   path = make_clockwise_square();
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);
   report( "fill-style-hole-from-close-rewinds", CGPathCalculateArea( path) < 0.0f);
   CGPathDestroy( path);

   /* Setting solid first appends a FillStyle command. Changing that to hole
    * must rewind as well.
    */
   path = make_clockwise_square();
   CGPathSetSubpathFillStyle( path, CGPathFillStyleSolid);
   CGPathSetSubpathFillStyle( path, CGPathFillStyleHole);
   report( "fill-style-hole-rewinds-existing", CGPathCalculateArea( path) < 0.0f);
   CGPathDestroy( path);

   return( 0);
}
