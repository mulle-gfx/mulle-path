/*
 * Circle Segment Rewinding Test
 * =============================
 *
 * PURPOSE:
 * This test verifies that circle segments behave correctly when rewound,
 * specifically testing that the interpolation follows the correct path.
 *
 * KEY POINTS TO UNDERSTAND:
 *
 * 1. COORDINATE SYSTEM:
 *    - Origin at (0,0)
 *    - X increases to the right
 *    - Y increases downward (typical screen coordinates)
 *    - Circle segment is defined by: center point, current point, end point
 *
 * 2. ORIGINAL PATH:
 *    - Start at (4,0) [0 degrees from center]
 *    - End at (0,4) [90 degrees from center]
 *    - Movement is counterclockwise
 *
 * 3. REWOUND PATH:
 *    - Start at (0,4) [90 degrees from center]
 *    - End at (4,0) [0 degrees from center]
 *    - Movement should be clockwise
 *
 * 4. THE ISSUE:
 *    - The original implementation forced all circle segments to always
 *      move counterclockwise regardless of what made geometric sense
 *    - This caused rewound paths to take the long way around (270 degrees)
 *      instead of the short way (90 degrees)
 *    - The path data was storing the correct points, but the interpolation
 *      was interpreting them incorrectly
 *
 * 5. THE SOLUTION:
 *    - Remove the forced counterclockwise behavior
 *    - Normalize angle difference to always take the shortest path [-π, π]
 *    - This ensures that both normal and rewound paths are interpolated correctly
 *
 * DEVELOPER NOTES:
 * - The SVG visualization at test/40-segments/rewind-quarter-circle.svg shows
 *   the geometry visually
 * - Be cautious about assumptions regarding how arcs traverse - always verify
 *   with actual coordinate data
 * - If rewinding behavior seems wrong, check the interpolation logic, not just
 *   the path data storage
 *
 * USER INTERACTION REVIEW:
 * The user was instrumental in guiding me to the root cause by:
 * 1. Pointing out when I was overcomplicating the visualization
 * 2. Directing me to focus on the core issue (CCW forcing) rather than complex solutions
 * 3. Asking specific, targeted questions about angle calculations
 * 4. Providing clear test output data that showed the discrepancy *
 * Lesson learned: Sometimes the simplest solution (removing a constraint) is better
 * than adding complexity (adding special case handling).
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

   mulle_printf("=== Quarter Circle Rewind Test ===\n\n");

   // PART 1: Normal quarter circle - we know this works
   mulle_printf("PART 1: Original quarter circle\n");
   path = CGPathCreate(NULL);
   CGPathMoveToPoint(path, CGPointMake(4.0f, 0.0f));

   // Dump path after MoveTo
   dump_path(path, "AFTER MOVE_TO");

   //
   // this creates a quarter circle from 4,0 to 0,4
   //
   CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),
                          4.0f,
                          CARadiansToAngle(0.0f),
                          0.25);

   // Dump path after adding arc
   dump_path(path, "AFTER ADDING ARC");

   point = _CGPathGetPointAtFraction(path, 0.0f);
   mulle_printf("t=0.0: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

   point = _CGPathGetPointAtFraction(path, 0.5f);
   mulle_printf("t=0.5: Expected (2.83,2.83), Got (%.2f,%.2f)\n", point.x, point.y);

   point = _CGPathGetPointAtFraction(path, 1.0f);
   mulle_printf("t=1.0: Expected (0,4), Got (%.1f,%.1f)\n", point.x, point.y);

   // Add detailed progression
   mulle_printf("\nDetailed progression before rewind:\n");
   for(int i = 0; i <= 10; i++) {
       float t = i / 10.0f;
       point = _CGPathGetPointAtFraction(path, t);
       mulle_printf("t=%.1f: (%.2f,%.2f)\n", t, point.x, point.y);
   }

   // PART 2: Rewind the subpath and test again
   mulle_printf("\nPART 2: After rewinding subpath\n");
   _CGPathRewindLastSubpath(path);

   // Dump path after rewinding
   dump_path(path, "AFTER REWINDING");

   point = _CGPathGetPointAtFraction(path, 0.0f);
   mulle_printf("t=0.0: Expected (0,4), Got (%.1f,%.1f)\n", point.x, point.y);

   point = _CGPathGetPointAtFraction(path, 0.5f);
   mulle_printf("t=0.5: Expected (2.83,2.83), Got (%.2f,%.2f)\n", point.x, point.y);

   point = _CGPathGetPointAtFraction(path, 1.0f);
   mulle_printf("t=1.0: Expected (4,0), Got (%.1f,%.1f)\n", point.x, point.y);

   // Add more detailed steps to see the full progression
   mulle_printf("\nDetailed progression after rewind:\n");
   for(int i = 0; i <= 10; i++) {
       float t = i / 10.0f;
       point = _CGPathGetPointAtFraction(path, t);
       mulle_printf("t=%.1f: (%.2f,%.2f)\n", t, point.x, point.y);
   }

   CGPathDestroy(path);
}

int   main(int argc, char *argv[])
{
   test_quarter_circle_rewind();
   return(0);
}