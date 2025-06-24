#define _GNU_SOURCE

#include <mulle-path/mulle-path.h>
#include <math.h>

void   test_line_reverse_basic(void)
{
    CGPoint start, end;
    CGPoint original_start, original_end;

    printf("=== Line Segment Reversal - Basic Tests ===\n\n");

    // Test 1: Simple coordinate reversal
    printf("Test 1: Basic coordinate reversal\n");
    start = CGPointMake(1.0f, 2.0f);
    end = CGPointMake(3.0f, 4.0f);
    original_start = start;
    original_end = end;

    _CGPathReverseLineSegment(&start, &end);

    printf("Original: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           original_start.x, original_start.y, original_end.x, original_end.y);
    printf("Reversed: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           start.x, start.y, end.x, end.y);
    printf("Start swapped correctly: %s\n",
           (CGPointEqualToPoint(start, original_end)) ? "YES" : "NO");
    printf("End swapped correctly: %s\n",
           (CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
    printf("\n");

    // Test 2: Zero coordinates
    printf("Test 2: Zero coordinate handling\n");
    start = CGPointMake(0.0f, 0.0f);
    end = CGPointMake(5.0f, -3.0f);
    original_start = start;
    original_end = end;

    _CGPathReverseLineSegment(&start, &end);

    printf("Original: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           original_start.x, original_start.y, original_end.x, original_end.y);
    printf("Reversed: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           start.x, start.y, end.x, end.y);
    printf("Swap correct: %s\n",
           (CGPointEqualToPoint(start, original_end) && CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
    printf("\n");

    // Test 3: Negative coordinates
    printf("Test 3: Negative coordinate handling\n");
    start = CGPointMake(-10.0f, -20.0f);
    end = CGPointMake(-5.0f, 15.0f);
    original_start = start;
    original_end = end;

    _CGPathReverseLineSegment(&start, &end);

    printf("Original: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           original_start.x, original_start.y, original_end.x, original_end.y);
    printf("Reversed: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           start.x, start.y, end.x, end.y);
    printf("Swap correct: %s\n",
           (CGPointEqualToPoint(start, original_end) && CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
    printf("\n");
}

void   test_line_reverse_edge_cases(void)
{
    CGPoint start, end;
    CGPoint original_start, original_end;

    printf("=== Line Segment Reversal - Edge Cases ===\n\n");

    // Test 1: Identical points
    printf("Test 1: Identical start and end points\n");
    start = CGPointMake(7.0f, 8.0f);
    end = CGPointMake(7.0f, 8.0f);

    _CGPathReverseLineSegment(&start, &end);

    printf("Both points (%.1f,%.1f) -> both points (%.1f,%.1f)\n",
           7.0f, 8.0f, start.x, start.y);
    printf("Points remain identical: %s\n",
           (CGPointEqualToPoint(start, CGPointMake(7.0f, 8.0f)) &&
            CGPointEqualToPoint(end, CGPointMake(7.0f, 8.0f))) ? "YES" : "NO");
    printf("\n");

    // Test 2: Very small differences (floating point precision)
    printf("Test 2: Floating point precision\n");
    start = CGPointMake(1.23456789f, -9.87654321f);
    end = CGPointMake(0.00001f, 999999.99999f);
    original_start = start;
    original_end = end;

    _CGPathReverseLineSegment(&start, &end);

    printf("Original: start(%.8f,%.8f) -> end(%.5f,%.5f)\n",
           original_start.x, original_start.y, original_end.x, original_end.y);
    printf("Reversed: start(%.5f,%.5f) -> end(%.8f,%.8f)\n",
           start.x, start.y, end.x, end.y);
    printf("Precision preserved: %s\n",
           (fabsf(start.x - original_end.x) < 0.000001f &&
            fabsf(start.y - original_end.y) < 0.000001f &&
            fabsf(end.x - original_start.x) < 0.000001f &&
            fabsf(end.y - original_start.y) < 0.000001f) ? "YES" : "NO");
    printf("\n");

    // Test 3: Large coordinate values
    printf("Test 3: Large coordinate values\n");
    start = CGPointMake(1000000.0f, -1000000.0f);
    end = CGPointMake(-999999.0f, 999999.0f);
    original_start = start;
    original_end = end;

    _CGPathReverseLineSegment(&start, &end);

    printf("Large values swapped correctly: %s\n",
           (CGPointEqualToPoint(start, original_end) && CGPointEqualToPoint(end, original_start)) ? "YES" : "NO");
    printf("\n");
}

void   test_line_reverse_double_reversal(void)
{
    CGPoint start, end;
    CGPoint original_start, original_end;

    printf("=== Line Segment Reversal - Double Reversal ===\n\n");

    printf("Test 1: Double reversal returns to original\n");
    start = CGPointMake(100.0f, 200.0f);
    end = CGPointMake(300.0f, 400.0f);
    original_start = start;
    original_end = end;

    printf("Original: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           original_start.x, original_start.y, original_end.x, original_end.y);

    // First reversal
    _CGPathReverseLineSegment(&start, &end);
    printf("After 1st reversal: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           start.x, start.y, end.x, end.y);

    // Second reversal
    _CGPathReverseLineSegment(&start, &end);
    printf("After 2nd reversal: start(%.1f,%.1f) -> end(%.1f,%.1f)\n",
           start.x, start.y, end.x, end.y);

    printf("Returned to original: %s\n",
           (CGPointEqualToPoint(start, original_start) && CGPointEqualToPoint(end, original_end)) ? "YES" : "NO");
    printf("\n");
}

void   test_line_reverse_multiple_operations(void)
{
    CGPoint segments[3][2];
    int i;

    printf("=== Line Segment Reversal - Multiple Segments ===\n\n");

    printf("Test 1: Multiple independent segments\n");

    // Initialize test segments
    segments[0][0] = CGPointMake(0.0f, 0.0f);   // start
    segments[0][1] = CGPointMake(10.0f, 0.0f);  // end

    segments[1][0] = CGPointMake(5.0f, 5.0f);
    segments[1][1] = CGPointMake(15.0f, 15.0f);

    segments[2][0] = CGPointMake(-5.0f, 10.0f);
    segments[2][1] = CGPointMake(5.0f, -10.0f);

    printf("Before reversal:\n");
    for(i = 0; i < 3; i++)
    {
        printf("  Segment %d: (%.1f,%.1f) -> (%.1f,%.1f)\n", i,
               segments[i][0].x, segments[i][0].y, segments[i][1].x, segments[i][1].y);
    }

    // Reverse all segments
    for(i = 0; i < 3; i++)
    {
        _CGPathReverseLineSegment(&segments[i][0], &segments[i][1]);
    }

    printf("After reversal:\n");
    for(i = 0; i < 3; i++)
    {
        printf("  Segment %d: (%.1f,%.1f) -> (%.1f,%.1f)\n", i,
               segments[i][0].x, segments[i][0].y, segments[i][1].x, segments[i][1].y);
    }

    // Verify each segment was reversed correctly
    int all_correct = 1;
    CGPoint expected_starts[] = {{10.0f, 0.0f}, {15.0f, 15.0f}, {5.0f, -10.0f}};
    CGPoint expected_ends[] = {{0.0f, 0.0f}, {5.0f, 5.0f}, {-5.0f, 10.0f}};

    for(i = 0; i < 3; i++)
    {
        if(!CGPointEqualToPoint(segments[i][0], expected_starts[i]) ||
           !CGPointEqualToPoint(segments[i][1], expected_ends[i]))
        {
            all_correct = 0;
            break;
        }
    }

    printf("All segments reversed correctly: %s\n", all_correct ? "YES" : "NO");
    printf("\n");
}

int   main(void)
{
    printf("CGPath Line Segment Reversal Test\n");
    printf("=================================\n\n");

    test_line_reverse_basic();
    test_line_reverse_edge_cases();
    test_line_reverse_double_reversal();
    test_line_reverse_multiple_operations();

    printf("CGPath Line Segment Reversal Test Complete\n");

    return(0);
}