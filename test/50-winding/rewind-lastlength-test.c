/*
 * Regression test: rewinding the last subpath must update _lastLength so
 * that CGPathGetLastCommand still points at the last command.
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
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 100.0f, 0.0f));
   CGPathAddCurveToPoint( path, CGPointMake( 100.0f, 50.0f),
                                CGPointMake( 50.0f, 100.0f),
                                CGPointMake( 0.0f, 100.0f));

   report( "lastlength-before-rewind", path->_lastLength == 7);

   _CGPathRewindLastSubpath( path);

   report( "lastlength-after-rewind", path->_lastLength == 3);
   report( "last-command-type-after-rewind",
           CGPathGetLastCommandType( path) == CGPathLineCommand);

   CGPathDestroy( path);

   return( 0);
}
