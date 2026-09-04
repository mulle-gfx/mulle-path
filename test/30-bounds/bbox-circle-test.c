/*
 * Circle Segment Bounding Box and Rewinding Test
 * ==============================================
 *
 * PURPOSE:
 * This test verifies two critical aspects of circle segments:
 * 1. Correct bounding box calculation for circle segments at various angles
 * 2. Proper behavior when circle segments are rewound
 *
 * KEY POINTS TO UNDERSTAND:
 *
 * 1. COORDINATE SYSTEM:
 *    - Origin at (0,0)
 *    - X increases to the right
 *    - Y increases downward (typical screen coordinates)
 *    - Circle segment is defined by: center point, current point, end point
 *
 * 2. BOUNDING BOX CALCULATION:
 *    - For a circle segment, the bounding box must precisely encompass the arc
 *    - Testing different angles ensures the calculation is correct in all cases
 *    - When rewound, the bounding box should remain geometrically identical
 *
 * 3. ORIGINAL PATH:
 *    - Test 1: Start at (4,0) [0 degrees], end at (0,4) [90 degrees]
 *    - Test 2: Start at (2.83,2.83) [45 degrees], end at 90 degrees further
 *    - Both move counterclockwise
 *
 * 4. REWOUND PATH:
 *    - Direction is reversed (end to start)
 *    - Movement should be clockwise (shortest path)
 *    - Bounding box should remain identical to original path
 *
 * 5. THE ISSUE BEING TESTED:
 *    - Original implementation forced all circle segments to always
 *      move counterclockwise regardless of geometric sense
 *    - This caused rewound paths to take the long way around (270 degrees)
 *      instead of the short way (90 degrees)
 *    - Incorrect interpolation would affect both visual rendering and bounding box
 *
 * 6. THE SOLUTION:
 *    - Remove the forced counterclockwise behavior
 *    - Normalize angle difference to always take the shortest path [-π, π]
 *    - Ensure bounding box calculation correctly encompasses the actual arc path
 *
 * DEVELOPER NOTES:
 * - The SVG visualization at test/40-segments/rewind-quarter-circle.svg shows
 *   the geometry visually for the axis-aligned case
 * - Testing at 45° angles checks that the bounding box works for non-axis-aligned arcs
 * - Correct bounding box calculation is critical for hit testing, layout, and rendering
 */

#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

// Define command names for readability
const char*   cmd_names[] = {
   "MoveTo",             // 0
   "LineTo",             // 1
   "BezierTo",           // 2
   "CloseSubpath",       // 3
   "FillStyle",          // 4
   "QuadTo",             // 5
   "CircleSegment"       // 6
};

void   dump_path(CGPath *path, const char* label)
{
   float         *f;
   unsigned int   i;
   unsigned int   n;
   int            cmd;

   mulle_printf("===== %s =====\n", label);
   f = _mulle_floatarray_get_floats(&path->_floats);
   n = _mulle_floatarray_get_count(&path->_floats);

   mulle_printf("Path contains %u floats\n", n);

   i = 0;
   while(i < n)
   {
      cmd = (int) f[i];
      mulle_printf("[%d] CMD: %d (%s) ", i, cmd, cmd_names[cmd]);
      i++;

      switch(cmd)
      {
      case 0: // MoveTo
         mulle_printf("(%.2f, %.2f)\n", f[i], f[i+1]);
         i += 2;
         break;

      case 1: // LineTo
         mulle_printf("(%.2f, %.2f)\n", f[i], f[i+1]);
         i += 2;
         break;

      case 2: // BezierTo
         mulle_printf("cp1=(%.2f, %.2f) cp2=(%.2f, %.2f) end=(%.2f, %.2f)\n",
                f[i], f[i+1], f[i+2], f[i+3], f[i+4], f[i+5]);
         i += 6;
         break;

      case 3: // CloseSubpath
         mulle_printf("\n");
         break;

      case 4: // FillStyle
         mulle_printf("%d\n", (int) f[i]);
         i += 1;
         break;

      case 5: // QuadTo
         mulle_printf("cp=(%.2f, %.2f) end=(%.2f, %.2f)\n", f[i], f[i+1], f[i+2], f[i+3]);
         i += 4;
         break;

      case 6: // CircleSegment
         mulle_printf("center=(%.2f, %.2f) end=(%.2f, %.2f)\n", f[i], f[i+1], f[i+2], f[i+3]);
         i += 4;
         break;

      default:
         mulle_printf("Unknown command\n");
         i++; // Skip unknown - might cause issues
      }
   }

   mulle_printf("\n");
}

void   test_quarter_circle_rewind(void)
{
   CGPathRef   path;
   CGPoint     point;
   CGRect      rect;

   mulle_printf("=== Quarter Circle Rewind Test ===\n\n");

   // PART 1: Normal quarter circle - we know this works
   mulle_printf("PART 1: Original quarter circle\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(4.0f, 0.0f));

   // Dump path after MoveTo
   dump_path(path, "AFTER MOVE_TO");

   CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          4.0f,
                          CARadiansToAngle(0.0f),    // start at 0° = (4,0)
                          -0.25);                    // -π/2 = -90° = (0,4) in screen coords

   // Dump path after adding arc
   dump_path(path, "AFTER ADDING ARC");


   rect = CGPathGetBounds( path);
   mulle_printf("BBox: %.1f,%.1f,%.1f,%.1f\n", rect.origin.x, rect.origin.y, rect.size.width, rect.size.width);


   // PART 2: Rewind the subpath and test again
   mulle_printf("\nPART 2: After rewinding subpath\n");
   _CGPathRewindLastSubpath(path);

   // Dump path after rewinding
   dump_path(path, "AFTER REWINDING");

   rect = CGPathGetBounds( path);
   mulle_printf("BBox: %.1f,%.1f,%.1f,%.1f\n", rect.origin.x, rect.origin.y, rect.size.width, rect.size.width);

   CGPathDestroy(path);
}

void test_offset_quarter_circle_rewind(void)
{
   CGPathRef   path;
   CGPoint     point;
   CGRect      rect;

   mulle_printf("=== 45° Offset Quarter Circle Test ===\n\n");

   // PART 1: 45° offset quarter circle
   mulle_printf("PART 1: 45° offset quarter circle\n");
   path = CGPathCreate(NULL);

   // Start at 45° (√2/2 * radius for both x and y)
   CGPathMoveToPoint(path, CGPointMake(2.83f, 2.83f));

   dump_path(path, "AFTER MOVE_TO");

   // Create an arc starting at 45° and sweeping 90° clockwise (-0.25)
   CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),   // center at origin
                          4.0f,                      // radius 4
                          CARadiansToAngle(M_PI/4),  // start at 45°
                          -0.25);                    // -0.25 = -90° (clockwise)

   dump_path(path, "AFTER ADDING ARC");

   rect = CGPathGetBounds(path);
   mulle_printf("BBox: %.1f,%.1f,%.1f,%.1f\n", rect.origin.x, rect.origin.y, rect.size.width, rect.size.height);

   // PART 2: Rewind the subpath and test again
   mulle_printf("\nPART 2: After rewinding subpath\n");
   _CGPathRewindLastSubpath(path);

   dump_path(path, "AFTER REWINDING");

   rect = CGPathGetBounds(path);
   mulle_printf("BBox: %.1f,%.1f,%.1f,%.1f\n", rect.origin.x, rect.origin.y, rect.size.width, rect.size.height);

   CGPathDestroy(path);
}

int   main(int argc, char *argv[])
{
   test_quarter_circle_rewind();
   test_offset_quarter_circle_rewind(); // Add the new test
   return(0);
}