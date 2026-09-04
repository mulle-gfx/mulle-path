#define _GNU_SOURCE
#include <mulle-path/mulle-path.h>

// Helper function to dump raw path data
static void dump_path_floats(CGPath *path, const char *label)
{
   float *f = _mulle_floatarray_get_floats(&path->_floats);
   unsigned int n = _mulle_floatarray_get_count(&path->_floats);

   mulle_printf("%s - Raw floats (%d total):\n", label, n);
   for(unsigned int i = 0; i < n; i++) {
      mulle_printf("  [%d] = %.6f", i, f[i]);
      if(i == 0 || (i > 0 && f[i-1] == 0.0f)) { // Likely command
         mulle_printf(" (cmd=%d)", (int)f[i]);
      }
      mulle_printf("\n");
   }
   mulle_printf("\n");
}

int main(void)
{
   CGPath *path = CGPathCreate(NULL);

   mulle_printf("=== Path Corruption Debug Test ===\n\n");

   // Create MINIMAL path - just first square from failing test
   mulle_printf("Building first square...\n");
   CGPathMoveToPoint(path, CGPointMake(0.0f, 0.0f));
   dump_path_floats(path, "After MoveTo(0,0)");

   CGPathAddLineToPoint(path, CGPointMake(5.0f, 0.0f));
   dump_path_floats(path, "After LineTo(5,0)");

   CGPathAddLineToPoint(path, CGPointMake(5.0f, 5.0f));
   dump_path_floats(path, "After LineTo(5,5)");

   CGPathAddLineToPoint(path, CGPointMake(0.0f, 5.0f));
   dump_path_floats(path, "After LineTo(0,5)");

   CGPathCloseSubpath(path);
   dump_path_floats(path, "After CloseSubpath");

   // Now add second square
   mulle_printf("Building second square...\n");
   CGPathMoveToPoint(path, CGPointMake(10.0f, 10.0f));
   dump_path_floats(path, "After MoveTo(10,10)");

   CGPathAddLineToPoint(path, CGPointMake(15.0f, 10.0f));
   dump_path_floats(path, "After LineTo(15,10)");

   // Now try the winding direction fix
   mulle_printf("Calling _CGPathFixWindingDirections...\n");
   _CGPathFixWindingDirections(path);
   dump_path_floats(path, "After winding fix");

   CGPathDestroy(path);
   return 0;
}