#include <iostream>
#include "../../coverage.h"

int main()
{
    const Map map{20, {}};
    Grid grid = buildGrid(map, 1);
    const Point a{0.5, 0.5}, b{1.5, 0.5};
    const double r = 1.1;
    const int expected = 8;
    applyNode(grid, map, a, r, PLACE);

    applyNode(grid, map, b, r, PLACE);
    const int actual = grid.covered_cells_count;

    std::cout << "A(0.5, 0.5), B(1.5, 0.5), r = 1.1, h = 1, no obstacles\n"
              << "Covered cells (5 + 5 - 2): expected " << expected
              << "   Actual: " << actual << '\n';
    if (actual != expected)
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
