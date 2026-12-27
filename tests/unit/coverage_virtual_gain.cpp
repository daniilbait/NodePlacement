#include <iostream>
#include "../../coverage.h"

int main()
{
    const Map map{20, {}};
    Grid grid = buildGrid(map, 1);
    const Point a{0.5, 0.5}, b{1.5, 0.5};
    const double r = 1.1;
    applyNode(grid, map, a, r, PLACE);
    const int expected_gain = 3, expected_covered = 5;

    const int actual_gain = gainCoverageVirtually(grid, map, b, r);

    std::cout << "A(0.5, 0.5), B(1.5, 0.5), r = 1.1, h = 1, no obstacles\n"
              << "Additional cells: expected " << expected_gain
              << "   Actual: " << actual_gain << '\n'
              << "Covered cells after virtual placement: expected " << expected_covered
              << "   Actual: " << grid.covered_cells_count << '\n';
    if (actual_gain != expected_gain || grid.covered_cells_count != expected_covered)
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
