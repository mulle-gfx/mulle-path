#include <mulle-path/mulle-path.h>

#include <stdio.h>


int   main( int argc, char *argv[])
{
   CGPath  *path;

   path = CGPathCreate( NULL);
   CGPathDestroy( path);

   return( 0);
}
