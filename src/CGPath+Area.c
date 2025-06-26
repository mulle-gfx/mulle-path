//
//  CGPath+Area.c
//  mulle-path
//
//  Calculation of signed area for paths
//

#include "CGPath.h"

//
// Helper function to calculate area for a section of path commands
// Returns the signed area of the provided commands
//
// This implementation uses the shoelace formula (also known as the surveyor's formula)
// for calculating polygon areas. For curved segments (quads, beziers, circles),
// the curves are approximated with discrete points to apply the same algorithm.
//
float _CGPathCalculateAreaForCommands(float *commands, unsigned int count)
{
    if (!commands || count == 0)
        return 0.0f;

    float          *f;
    float          *sentinel;
    float           area = 0.0f;
    CGPoint         first_point = CGPointZero;
    CGPoint         prev_point = CGPointZero;
    CGPoint         current_point = CGPointZero;
    int             cmd;
    int             is_first_point = 1;
    int             is_in_subpath = 0;

    f = commands;
    sentinel = &commands[count];

    while (f < sentinel)
    {
        cmd = (int)*f++;

        switch (cmd)
        {
            case CGPathMoveCommand:
                // If we were in a previous subpath, close it
                if (is_in_subpath && !is_first_point) {
                    // Add final segment back to first point
                    area += (prev_point.x * first_point.y - first_point.x * prev_point.y);
                }

                current_point = CGPointMake(*f, *(f+1));
                f += 2;
                first_point = current_point;
                prev_point = current_point;
                is_first_point = 0;
                is_in_subpath = 1;
                break;

            case CGPathLineCommand:
                current_point = CGPointMake(*f, *(f+1));
                f += 2;

                // Add contribution to area using shoelace formula
                area += (prev_point.x * current_point.y - current_point.x * prev_point.y);

                prev_point = current_point;
                break;

            case CGPathQuadCommand:
                {
                    CGPoint control = CGPointMake(*f, *(f+1));
                    f += 2;
                    current_point = CGPointMake(*f, *(f+1));
                    f += 2;

                    // For quadratic curves, approximate with two segments
                    CGPoint mid1 = CGPointMake(
                        0.5f * prev_point.x + 0.5f * control.x,
                        0.5f * prev_point.y + 0.5f * control.y
                    );

                    CGPoint mid2 = CGPointMake(
                        0.5f * control.x + 0.5f * current_point.x,
                        0.5f * control.y + 0.5f * current_point.y
                    );

                    // Add area contributions
                    area += (prev_point.x * mid1.y - mid1.x * prev_point.y);
                    area += (mid1.x * mid2.y - mid2.x * mid1.y);
                    area += (mid2.x * current_point.y - current_point.x * mid2.y);

                    prev_point = current_point;
                }
                break;

            case CGPathBezierCommand:
                {
                    CGPoint cp1 = CGPointMake(*f, *(f+1));
                    f += 2;
                    CGPoint cp2 = CGPointMake(*f, *(f+1));
                    f += 2;
                    current_point = CGPointMake(*f, *(f+1));
                    f += 2;

                    // For cubic curves, approximate with three segments
                    CGPoint mid1 = CGPointMake(
                        0.75f * prev_point.x + 0.25f * cp1.x,
                        0.75f * prev_point.y + 0.25f * cp1.y
                    );

                    CGPoint mid2 = CGPointMake(
                        0.25f * prev_point.x + 0.5f * cp1.x + 0.25f * cp2.x,
                        0.25f * prev_point.y + 0.5f * cp1.y + 0.25f * cp2.y
                    );

                    CGPoint mid3 = CGPointMake(
                        0.25f * cp1.x + 0.5f * cp2.x + 0.25f * current_point.x,
                        0.25f * cp1.y + 0.5f * cp2.y + 0.25f * current_point.y
                    );

                    // Add area contributions
                    area += (prev_point.x * mid1.y - mid1.x * prev_point.y);
                    area += (mid1.x * mid2.y - mid2.x * mid1.y);
                    area += (mid2.x * mid3.y - mid3.x * mid2.y);
                    area += (mid3.x * current_point.y - current_point.x * mid3.y);

                    prev_point = current_point;
                }
                break;

            case CGPathCircleSegmentCommand:
                {
                    CGPoint center = CGPointMake(*f, *(f+1));
                    f += 2;
                    current_point = CGPointMake(*f, *(f+1));
                    f += 2;

                    float radius = sqrt(
                        (prev_point.x - center.x) * (prev_point.x - center.x) +
                        (prev_point.y - center.y) * (prev_point.y - center.y)
                    );

                    // Get angles
                    float start_angle = atan2f(prev_point.y - center.y, prev_point.x - center.x);
                    float end_angle = atan2f(current_point.y - center.y, current_point.x - center.x);

                    // Calculate angle difference ensuring we take the shortest path
                    float angle_diff = end_angle - start_angle;
                    if (angle_diff > M_PI) angle_diff -= 2.0f * M_PI;
                    if (angle_diff < -M_PI) angle_diff += 2.0f * M_PI;

                    // Sample points along the arc to approximate area
                    const int NUM_SAMPLES = 8;
                    CGPoint last_sample = prev_point;

                    for (int i = 1; i <= NUM_SAMPLES; i++) {
                        float t = (float)i / NUM_SAMPLES;
                        float angle = start_angle + angle_diff * t;

                        CGPoint sample = CGPointMake(
                            center.x + radius * cosf(angle),
                            center.y + radius * sinf(angle)
                        );

                        // Add area contribution
                        area += (last_sample.x * sample.y - sample.x * last_sample.y);

                        last_sample = sample;
                    }

                    prev_point = current_point;
                }
                break;

            case CGPathCloseSubpathCommand:
                // Close the path by connecting back to the first point
                area += (prev_point.x * first_point.y - first_point.x * prev_point.y);
                is_in_subpath = 0;
                break;

            case CGPathFillStyleCommand:
                // Skip fill style command for area calculation
                f += 1;
                break;

            default:
                // Unknown command
                break;
        }
    }

    // If we ended without a close command, close it implicitly
    if (is_in_subpath && !is_first_point) {
        area += (prev_point.x * first_point.y - first_point.x * prev_point.y);
    }

    return area * 0.5f;
}

//
// Calculate the signed area of a path or subpath
// NOTE: This function calculates the raw geometric area of paths.
// It does not currently handle subpaths marked as holes (CGPathFillStyleHole)
// by subtracting their areas from the total. Each subpath's area is simply added
// to the total, regardless of its fill style.
//
// Returns:
//   Positive area = Clockwise winding (CW)
//   Negative area = Counter-clockwise winding (CCW)
//
float CGPathCalculateArea(CGPath *path)
{
    if (!path)
        return 0.0f;

    unsigned int count = _mulle_floatarray_get_count(&path->_floats);
    if (count == 0)
        return 0.0f;

    float *floats = _mulle_floatarray_get_floats(&path->_floats);

    // Use the helper function to calculate area for the entire path
    return _CGPathCalculateAreaForCommands(floats, count);
}

//
// Check if a path has clockwise winding (positive area)
//
int CGPathIsClockwise(CGPath *path)
{
    return CGPathCalculateArea(path) > 0.0f;
}

//
// Check if a path has counter-clockwise winding (negative area)
//
int CGPathIsCounterClockwise(CGPath *path)
{
    return CGPathCalculateArea(path) < 0.0f;
}