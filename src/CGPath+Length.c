//
// Copyright (c) 2020 Nat!, Mulle kybernetiK
//
#include "CGPath.h"


float _CGPathBezierLength(CGPoint p0, CGPoint p1, CGPoint p2, CGPoint p3, int depth)
{
    if (depth > 8) {
        // Fallback to chord length at max recursion
        float dx = p3.x - p0.x;
        float dy = p3.y - p0.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // Calculate chord length and control polygon length
    float chord_dx = p3.x - p0.x;
    float chord_dy = p3.y - p0.y;
    float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

    float control_length = 0.0f;
    float dx, dy;

    dx = p1.x - p0.x; dy = p1.y - p0.y;
    control_length += sqrtf(dx * dx + dy * dy);
    dx = p2.x - p1.x; dy = p2.y - p1.y;
    control_length += sqrtf(dx * dx + dy * dy);
    dx = p3.x - p2.x; dy = p3.y - p2.y;
    control_length += sqrtf(dx * dx + dy * dy);

    // If the difference is small enough, use average
    if (fabsf(control_length - chord_length) < 0.5f) {
        return (control_length + chord_length) * 0.5f;
    }

    // Subdivide the curve
    CGPoint q0, q1, q2, q3, r0, r1, r2, r3;

    // Left half
    q0.x = p0.x;
    q0.y = p0.y;
    q1.x = (p0.x + p1.x) * 0.5f;
    q1.y = (p0.y + p1.y) * 0.5f;
    q2.x = (p0.x + 2*p1.x + p2.x) * 0.25f;
    q2.y = (p0.y + 2*p1.y + p2.y) * 0.25f;
    q3.x = (p0.x + 3*p1.x + 3*p2.x + p3.x) * 0.125f;
    q3.y = (p0.y + 3*p1.y + 3*p2.y + p3.y) * 0.125f;

    // Right half
    r0 = q3;
    r1.x = (p1.x + 2*p2.x + p3.x) * 0.25f;
    r1.y = (p1.y + 2*p2.y + p3.y) * 0.25f;
    r2.x = (p2.x + p3.x) * 0.5f;
    r2.y = (p2.y + p3.y) * 0.5f;
    r3.x = p3.x;
    r3.y = p3.y;

    return _CGPathBezierLength(q0, q1, q2, q3, depth + 1) +
           _CGPathBezierLength(r0, r1, r2, r3, depth + 1);
}

float _CGPathQuadLength(CGPoint p0, CGPoint p1, CGPoint p2, int depth)
{
    if (depth > 8) {
        // Fallback to chord length at max recursion
        float dx = p2.x - p0.x;
        float dy = p2.y - p0.y;
        return sqrtf(dx * dx + dy * dy);
    }

    // Calculate chord length and control polygon length
    float chord_dx = p2.x - p0.x;
    float chord_dy = p2.y - p0.y;
    float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

    float dx1 = p1.x - p0.x, dy1 = p1.y - p0.y;
    float dx2 = p2.x - p1.x, dy2 = p2.y - p1.y;
    float control_length = sqrtf(dx1 * dx1 + dy1 * dy1) + sqrtf(dx2 * dx2 + dy2 * dy2);

    // If the difference is small enough, use average
    if (fabsf(control_length - chord_length) < 0.5f) {
        return (control_length + chord_length) * 0.5f;
    }

    // Subdivide the curve
    CGPoint q0, q1, q2, r0, r1, r2;

    // Left half
    q0 = p0;
    q1.x = (p0.x + p1.x) * 0.5f;
    q1.y = (p0.y + p1.y) * 0.5f;
    q2.x = (p0.x + 2*p1.x + p2.x) * 0.25f;
    q2.y = (p0.y + 2*p1.y + p2.y) * 0.25f;

    // Right half
    r0 = q2;
    r1.x = (p1.x + p2.x) * 0.5f;
    r1.y = (p1.y + p2.y) * 0.5f;
    r2 = p2;

    return _CGPathQuadLength(q0, q1, q2, depth + 1) +
           _CGPathQuadLength(r0, r1, r2, depth + 1);
}


CGFloat   CGPathComputeLength( CGPathRef path)
{
    unsigned int    n;
    float           *f;
    float           *sentinel;
    float           a0, a1, radius;
    CGFloat         length;
    CGPoint         current_point;
    CGPoint         subpath_start;
    CGPoint         point, cp1, cp2;
    float           dx, dy;

    if( ! path)
       return 0.0f;

    length          = 0.0f;
    current_point   = CGPointMake( 0, 0);
    subpath_start   = CGPointMake( 0, 0);
    n               = _mulle_floatarray_get_count(&path->_floats);
    f               = _mulle_floatarray_get_floats(&path->_floats);
    sentinel        = &f[n];

    while (f < sentinel) {
        switch ((int)*f++) {
        case CGPathMoveCommand:
            current_point.x = *f++;
            current_point.y = *f++;
            subpath_start = current_point;
            break;

        case CGPathLineCommand:
            point.x = *f++;
            point.y = *f++;
            dx = point.x - current_point.x;
            dy = point.y - current_point.y;
            length += sqrtf(dx * dx + dy * dy);
            current_point = point;
            break;

        case CGPathBezierCommand:
            cp1.x = *f++;
            cp1.y = *f++;
            cp2.x = *f++;
            cp2.y = *f++;
            point.x = *f++;
            point.y = *f++;
            length += _CGPathBezierLength(current_point, cp1, cp2, point, 0);
            current_point = point;
            break;

        case CGPathQuadCommand:
            cp1.x = *f++;
            cp1.y = *f++;
            point.x = *f++;
            point.y = *f++;
            length += _CGPathQuadLength(current_point, cp1, point, 0);
            current_point = point;
            break;

        case CGPathCircleSegmentCommand:
        {
            CGPoint end_point;
            float direction;

            end_point.x = *f++;
            end_point.y = *f++;
            radius = *f++;
            direction = *f++;

            // Calculate arc length from current_point to end_point
            float chord_dx = end_point.x - current_point.x;
            float chord_dy = end_point.y - current_point.y;
            float chord_length = sqrtf(chord_dx * chord_dx + chord_dy * chord_dy);

            if(chord_length <= 2.0f * radius && chord_length > 1e-6f)
            {
                // Calculate circle center
                CGPoint mid_point = CGPointMake((current_point.x + end_point.x) / 2.0f,
                                               (current_point.y + end_point.y) / 2.0f);

                float h = sqrtf(radius * radius - (chord_length * chord_length) / 4.0f);

                float perp_x = -chord_dy / chord_length;
                float perp_y = chord_dx / chord_length;

                if(direction == CARotationDirectionClockWise) {
                    perp_x = -perp_x;
                    perp_y = -perp_y;
                }

                CGPoint center = CGPointMake(mid_point.x + h * perp_x,
                                           mid_point.y + h * perp_y);

                // Calculate angles and arc length
                float a0 = atan2f(current_point.y - center.y, current_point.x - center.x);
                float a1 = atan2f(end_point.y - center.y, end_point.x - center.x);

                float angle_diff = a1 - a0;
                if(direction == CARotationDirectionCounterClockWise && angle_diff < 0) {
                    angle_diff += 2.0f * M_PI;
                } else if(direction == CARotationDirectionClockWise && angle_diff > 0) {
                    angle_diff -= 2.0f * M_PI;
                }

                length += radius * fabsf(angle_diff);
            }
            else
            {
                // Degenerate case: treat as straight line
                length += chord_length;
            }

            current_point = end_point;
            break;
        }

        case CGPathCloseSubpathCommand:
            dx = subpath_start.x - current_point.x;
            dy = subpath_start.y - current_point.y;
            length += sqrtf(dx * dx + dy * dy);
            current_point = subpath_start;
            break;

        case CGPathFillStyleCommand:
            (void)*f++; // skip winding value
            break;
        }
    }

    return( length);
}

