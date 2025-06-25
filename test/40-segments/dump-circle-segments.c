#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void dump_path_segments(CGPath *path)
{
    unsigned int n;
    float *f;
    float *sentinel;
    int segment_count = 0;
    CGPoint current_point = CGPointMake(0, 0);

    mulle_printf("=== RAW PATH SEGMENT DUMP ===\n");

    n = _mulle_floatarray_get_count(&path->_floats);
    f = _mulle_floatarray_get_floats(&path->_floats);
    sentinel = &f[n];

    mulle_printf("Total floats in path: %d\n\n", n);

    while (f < sentinel) {
        int cmd = (int)*f++;
        segment_count++;

        mulle_printf("Segment %d: Command = %d\n", segment_count, cmd);

        switch (cmd) {
        case 0: // CGPathMoveCommand
        {
            float x = *f++;
            float y = *f++;
            current_point = CGPointMake(x, y);
            mulle_printf("  MoveTo: (%.6f, %.6f)\n", x, y);
            break;
        }
        case 1: // CGPathLineCommand
        {
            float x = *f++;
            float y = *f++;
            mulle_printf("  LineTo: from (%.6f, %.6f) to (%.6f, %.6f)\n",
                        current_point.x, current_point.y, x, y);
            current_point = CGPointMake(x, y);
            break;
        }
        case 6: // CGPathCircleSegmentCommand
        {
            float center_x = *f++;
            float center_y = *f++;
            float end_x = *f++;
            float end_y = *f++;

            mulle_printf("  CircleSegment:\n");
            mulle_printf("    Start point: (%.6f, %.6f)\n", current_point.x, current_point.y);
            mulle_printf("    Center:      (%.6f, %.6f)\n", center_x, center_y);
            mulle_printf("    End point:   (%.6f, %.6f)\n", end_x, end_y);

            // Calculate angles for verification
            float start_angle = atan2f(current_point.y - center_y, current_point.x - center_x);
            float end_angle = atan2f(end_y - center_y, end_x - center_x);
            float radius_start = sqrtf((current_point.x - center_x) * (current_point.x - center_x) +
                                     (current_point.y - center_y) * (current_point.y - center_y));
            float radius_end = sqrtf((end_x - center_x) * (end_x - center_x) +
                                   (end_y - center_y) * (end_y - center_y));

            mulle_printf("    Start angle: %.6f rad (%.1f°)\n", start_angle, start_angle * 180.0f / M_PI);
            mulle_printf("    End angle:   %.6f rad (%.1f°)\n", end_angle, end_angle * 180.0f / M_PI);
            mulle_printf("    Start radius: %.6f\n", radius_start);
            mulle_printf("    End radius:   %.6f\n", radius_end);

            float angle_diff = end_angle - start_angle;
            if (angle_diff > M_PI) angle_diff -= 2.0f * M_PI;
            else if (angle_diff < -M_PI) angle_diff += 2.0f * M_PI;
            mulle_printf("    Angle diff:  %.6f rad (%.1f°)\n", angle_diff, angle_diff * 180.0f / M_PI);

            current_point = CGPointMake(end_x, end_y);
            break;
        }
        default:
            mulle_printf("  Other command, skipping remaining data\n");
            // Skip remaining data for unknown commands
            goto done;
        }
        mulle_printf("\n");
    }

done:
    mulle_printf("=== END DUMP ===\n\n");
}

int main(void)
{
    CGPath *path;

    mulle_printf("Creating full circle path...\n");

    path = CGPathCreate(NULL);
    CGPathAddArcWithCenter(path,
                          CGPointMake(0.0f, 0.0f),    // center
                          1.0f,                        // radius
                          CAAngleN,                    // start angle (270°)
                          1.0);                        // full circle CCW

    dump_path_segments(path);

    CGPathDestroy(path);
    return 0;
}