#include <iostream>
#include "../../placement.h"

int main()
{
    const Map map{20, {makeRect(0, 0, 1, 4, 0)}};
    const Point a{-2, 0}, b{2, 0};
    const double r = 5;
    const bool expected = false;

    const bool actual = isPointsLinked(map, a, b, r);

    std::cout << "A(-2, 0), B(2, 0), d = 4, r = 5, wall: center (0, 0), width 1, height 4, angle 0\n"
              << std::boolalpha << "Expected: " << expected
              << "   Actual: " << actual << '\n';
    if (actual != expected)
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
