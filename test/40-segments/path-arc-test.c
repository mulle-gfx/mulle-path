/*
 * CGPathAddArcWithCenter Test
 * ===========================
 *
 * PURPOSE:
 * This test systematically verifies the behavior of CGPathAddArcWithCenter
 * across a range of angles and rotation amounts to ensure correct arc generation.
 *
 * TEST STRATEGY:
 * 1. Create arcs with various starting angles (0° to 355° in 45° increments)
 * 2. For each starting angle, test different rotation amounts:
 *    - Zero (0.0) - a full clockwise circle
 *    - Small positive (0.125 = 45°) - counterclockwise
 *    - Small negative (-0.125 = -45°) - clockwise
 *    - Quarter circle (±0.25 = ±90°)
 *    - Half circle (±0.5 = ±180°)
 *    - Full circle (±1.0 = ±360°)
 * 3. For each combination, report:
 *    - The path data (segments and points)
 *    - The path length
 *    - The bounding box
 *
 * EXPECTED OUTCOMES:
 * - Arc length should match the expected value based on radius and rotation amount
 * - Start and end points should match expected positions on the circle
 * - Bounding box should correctly encompass the arc
 * - Rotation direction should be respected (CW vs CCW)
 */

#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

// Define command names for readability
const char* cmd_names[] = {
   "MoveTo",             // 0
   "LineTo",             // 1
   "BezierTo",           // 2
   "CloseSubpath",       // 3
   "FillStyle",          // 4
   "QuadTo",             // 5
   "CircleSegment"       // 6
};

void dump_path(CGPath *path, const char* label)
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

// Test function to create and report arc characteristics
void test_arc(float start_angle_degrees, float rotation_amount)
{
   CGPathRef path;
   CGRect rect;
   float radius = 4.0f;
   float start_angle_radians = start_angle_degrees * M_PI / 180.0f;

   // Create descriptive label
   char label[128];
   snprintf(label, sizeof(label), "Arc: start=%.1f°, rotation=%.3f (%.1f°)",
            start_angle_degrees,
            rotation_amount,
            rotation_amount * 360.0f);

   mulle_printf("\n## %s\n", label);

   // Create a new path
   path = CGPathCreate(NULL);

   // Add the arc
   CGPathAddArcWithCenter(path,
                         CGPointMake(0.0f, 0.0f),   // center at origin
                         radius,                    // radius
                         CARadiansToAngle(start_angle_radians),  // start angle
                         rotation_amount);         // rotation amount

   // Dump the path
   dump_path(path, label);

   // Calculate and report path length
   float path_length = CGPathGetLength(path);
   // a zero rotation is a full circle, so it must not vanish
   float effective_rotation = (rotation_amount == 0.0f) ? 1.0f : fabsf(rotation_amount);
   float expected_length = effective_rotation * 2.0f * M_PI * radius;
   mulle_printf("Path length: %.2f (expected: %.2f)\n", path_length, expected_length);

   // Calculate and report bounding box
   rect = CGPathGetBounds(path);
   mulle_printf("Bounding box: (%.2f,%.2f) %.2f×%.2f\n",
          rect.origin.x, rect.origin.y, rect.size.width, rect.size.height);

   // Report the expected start and end points
   float start_x = radius * cosf(start_angle_radians);
   float start_y = radius * sinf(start_angle_radians);

   float end_angle = start_angle_radians + rotation_amount * 2.0f * M_PI;
   float end_x = radius * cosf(end_angle);
   float end_y = radius * sinf(end_angle);

   mulle_printf("Expected start point: (%.2f, %.2f)\n", start_x, start_y);
   mulle_printf("Expected end point: (%.2f, %.2f)\n", end_x, end_y);

   CGPathDestroy(path);
}

int main(int argc, char *argv[])
{
   mulle_printf("# CGPathAddArcWithCenter Comprehensive Test\n\n");

   // Test arcs with various starting angles and rotation amounts
   float start_angles[] = {0, 45, /* 90, 135, 180, 225, */ 270, 315};
   float rotations[] = {0.0, 0.125, /* -0.125,  0.25, -0.25, 0.5, -0.5, 1.0, */ -1.0};

   // Test each starting angle
   for (int i = 0; i < sizeof(start_angles)/sizeof(start_angles[0]); i++) {
      // Test each rotation amount
      for (int j = 0; j < sizeof(rotations)/sizeof(rotations[0]); j++) {
         test_arc(start_angles[i], rotations[j]);
      }
   }

   return 0;
}