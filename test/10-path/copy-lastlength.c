//
// copy-lastlength.c
//
// A copied path must keep working with the command-inspecting API.
// CGPathGetLastCommandType() on a copy has to report the real last command.
//
#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>


int   main( void)
{
   CGPath   *path;
   CGPath   *copy;

   path = CGPathCreate( NULL);
   CGPathMoveToPoint( path, CGPointMake( 0.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 0.0f));
   CGPathAddLineToPoint( path, CGPointMake( 10.0f, 10.0f));
   CGPathCloseSubpath( path);

   mulle_printf( "original last command: %d\n", CGPathGetLastCommandType( path));

   copy = CGPathCopy( path, NULL);
   mulle_printf( "copy last command:     %d\n", CGPathGetLastCommandType( copy));

   CGPathDestroy( copy);
   CGPathDestroy( path);
   return( 0);
}
