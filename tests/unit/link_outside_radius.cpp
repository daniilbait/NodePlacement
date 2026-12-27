#include <iostream>
#include "../../placement.h"

int main()
{
    const Map map{20, {}};
    const Point a{-2, 0}, b{2, 0};
    const double r = 3;
    const bool expected = false;

    const bool actual = isPointsLinked(map, a, b, r);

    std::cout << "A(-2, 0), B(2, 0), d = 4, r = 3, no obstacles\n"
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
