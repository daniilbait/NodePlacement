#include <iostream>
#include "../../coverage.h"

int main()
{
    const Map map{20, {}};
    Grid grid = buildGrid(map, 1);
    const Point node{0.5, 0.5};
    const double r = 1.1;
    const int expected = 5;

    const auto cells = applyNode(grid, map, node, r, PLACE);

    std::cout << "Node(0.5, 0.5), r = 1.1, h = 1, no obstacles\n"
              << "Cells in returned list: expected " << expected
              << "   Actual: " << cells.size() << '\n'
              << "Covered cells: expected " << expected
              << "   Actual: " << grid.covered_cells_count << '\n';
    if (cells.size() != expected || grid.covered_cells_count != expected)
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
