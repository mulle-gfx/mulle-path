#include <mulle-path/mulle-path.h>
#include <stdio.h>

static void test_rewind_subpath( CGPath *path)
{
   float          *f;
   unsigned int    n;
   float          *original_subpath_start;
   float          *sentinel;
   float          *subpath_data_start;
   unsigned int    subpath_data_length;
   CGPoint         start_point;
   CGPoint         end_point;
   float          *temp_current;
   float          *temp_storage;
   float          *write_pos;

   if( ! path)
      return;

   n        = _mulle_floatarray_get_count( &path->_floats);
   f        = _mulle_floatarray_get_floats( &path->_floats);
   sentinel = &f[ n];

   // Find last MoveTo
   original_subpath_start = NULL;
   float *current = f;
   while( current < sentinel)
   {
      if( (int) *current == CGPathMoveCommand)
         original_subpath_start = current;

      current++;
      switch( (int) *(current-1))
      {
      case CGPathMoveCommand:
      case CGPathLineCommand:        current += 2; break;
      case CGPathQuadCommand:        current += 4; break;
      case CGPathCircleSegmentCommand:  current += 4; break;
      case CGPathBezierCommand:         current += 6; break;
      case CGPathFillStyleCommand:   current += 1; break;
      case CGPathCloseSubpathCommand: break;
      }
   }

   if( ! original_subpath_start)
      return;

   start_point = CGPointMake( *(original_subpath_start + 1), *(original_subpath_start + 2));
   subpath_data_start  = original_subpath_start + 3;
   subpath_data_length = sentinel - subpath_data_start;

   if( subpath_data_length == 0)
      return;

   // Calculate end point
   CGPoint current_point = start_point;
   temp_current = subpath_data_start;
   while( temp_current < subpath_data_start + subpath_data_length)
   {
      int cmd = (int) *temp_current++;
      switch( cmd)
      {
      case CGPathLineCommand:
         current_point = CGPointMake( *temp_current, *(temp_current + 1));
         temp_current += 2;
         break;
      case CGPathBezierCommand:
         current_point = CGPointMake( *(temp_current + 4), *(temp_current + 5));
         temp_current += 6;
         break;
      case CGPathFillStyleCommand:   temp_current++; break;
      case CGPathCloseSubpathCommand: current_point = start_point; break;
      }
   }
   end_point = current_point;

   // PROPER COPY APPROACH (like src/CGPath.c):
   // 1. Allocate temp storage
   temp_storage = malloc( subpath_data_length * sizeof( float));
   memcpy( temp_storage, subpath_data_start, subpath_data_length * sizeof( float));

   // 2. Parse temp forward, write original backward
   temp_current = temp_storage;
   write_pos    = subpath_data_start + subpath_data_length;
   current_point = start_point;

   while( temp_current < temp_storage + subpath_data_length)
   {
      int cmd = (int) *temp_current;
      int cmd_size;

      switch( cmd)
      {
      case CGPathLineCommand:
         cmd_size = 3;
         write_pos -= cmd_size;
         *write_pos = *temp_current;  // command
         *(write_pos + 1) = current_point.x;  // reverse: go TO current pos
         *(write_pos + 2) = current_point.y;
         current_point = CGPointMake( *(temp_current + 1), *(temp_current + 2)); // update current
         break;

      case CGPathBezierCommand:
         // Reverse bezier geometry
         CGPoint cp1 = CGPointMake( *(temp_current + 1), *(temp_current + 2));
         CGPoint cp2 = CGPointMake( *(temp_current + 3), *(temp_current + 4));
         CGPoint end = CGPointMake( *(temp_current + 5), *(temp_current + 6));

         cmd_size = 7;
         write_pos -= cmd_size;
         *write_pos = *temp_current;      // command
         *(write_pos + 1) = cp2.x;        // swap control points
         *(write_pos + 2) = cp2.y;
         *(write_pos + 3) = cp1.x;
         *(write_pos + 4) = cp1.y;
         *(write_pos + 5) = current_point.x;  // end = current pos
         *(write_pos + 6) = current_point.y;

         current_point = end;  // update current
         break;

      default:
         goto done;
      }

      temp_current += cmd_size;
   }

   // 3. Update MoveTo to end point
   *(original_subpath_start + 1) = end_point.x;
   *(original_subpath_start + 2) = end_point.y;

done:
   free( temp_storage);
   mulle_fprintf( stderr, "DEBUG: Properly reversed using temp copy approach\n");
}

static void print_path_data( CGPath *path, const char *label)
{
   float          *f;
   unsigned int    n;
   float          *sentinel;

   mulle_printf("%s:\n", label);

   if( ! path)
   {
      mulle_printf("  NULL path\n");
      return;
   }

   n        = _mulle_floatarray_get_count( &path->_floats);
   f        = _mulle_floatarray_get_floats( &path->_floats);
   sentinel = &f[ n];

   while( f < sentinel)
   {
      switch( (int) *f++)
      {
      case CGPathMoveCommand:
         mulle_printf("  MoveTo(%.1f, %.1f)\n", *f, *(f+1));
         f += 2;
         break;

      case CGPathLineCommand:
         mulle_printf("  LineTo(%.1f, %.1f)\n", *f, *(f+1));
         f += 2;
         break;

      case CGPathFillStyleCommand:
         mulle_printf("  FillStyle(%d)\n", (int)*f);
         f += 1;
         break;

      case CGPathCloseSubpathCommand:
         mulle_printf("  Close\n");
         break;

      case CGPathBezierCommand:
         mulle_printf("  Bezier cp1(%.1f, %.1f) cp2(%.1f, %.1f) end(%.1f, %.1f)\n",
                *f, *(f+1), *(f+2), *(f+3), *(f+4), *(f+5));
         f += 6;
         break;

      default:
         mulle_printf("  Unknown command: %d\n", (int)*(f-1));
         goto done;
      }
   }

done:
   mulle_printf("\n");
}

static void test_interpolation( CGPath *path, const char *label)
{
   CAPose   pose;
   float    t;

   mulle_printf("%s interpolation:\n", label);

   for( t = 0.0f; t <= 1.0f; t += 0.25f)
   {
      // Use _CGPathGetPoseAtFraction which doesn't auto-correct winding
      pose = _CGPathGetPoseAtFraction( path, t);
      mulle_printf("  t=%.2f: pos(%.1f, %.1f)\n", t, pose.position.x, pose.position.y);
   }
   mulle_printf("\n");
}

void test_shape_reverse( void)
{
   CGPath    *path;
   CGPoint    start, cp1, cp2, end;

   mulle_printf("=== Shape Reverse Test ===\n\n");

   // Create question mark-like shape with bezier instead of arc
   path  = CGPathCreate( NULL);
   start = CGPointMake( 10.0f, 10.0f);
   cp1   = CGPointMake( 10.0f, 30.0f);  // Control point 1
   cp2   = CGPointMake( 30.0f, 30.0f);  // Control point 2
   end   = CGPointMake( 30.0f, 10.0f);

   // MoveTo start
   CGPathMoveToPoint( path, start);

   // Bezier curve (this should connect to current position)
   CGPathAddCurveToPoint( path, cp1, cp2, CGPointMake( 20.0f, 15.0f));

   // LineTo for the straight part
   CGPathAddLineToPoint( path, end);

   mulle_printf("Original curve: start(%.1f,%.1f) -> bezier -> end(%.1f,%.1f)\n",
          start.x, start.y, end.x, end.y);

   print_path_data( path, "BEFORE reversal");
   test_interpolation( path, "BEFORE");

   // Apply reversal directly using the library function
   mulle_fprintf(stderr, "DEBUG: Using _CGPathRewindLastSubpath for direct path reversal\n");
   _CGPathRewindLastSubpath(path);

   print_path_data( path, "AFTER reversal");
   test_interpolation( path, "AFTER");

   mulle_printf("Expected behavior after reversal:\n");
   mulle_printf("- MoveTo should be at end point (30.0, 10.0)\n");
   mulle_printf("- Should trace back: end -> bezier (reversed) -> start\n");
   mulle_printf("- Interpolation positions should be same points in reverse order\n");

   CGPathDestroy( path);
}

int main( int argc, char *argv[])
{
   test_shape_reverse();
   return( 0);
}