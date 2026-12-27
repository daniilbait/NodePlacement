#include <iostream>
#include "../../coverage.h"

int main()
{
    const Map map{20, {}};
    Grid grid = buildGrid(map, 1);
    const Point a{0.5, 0.5}, b{1.5, 0.5};
    const double r = 1.1;
    applyNode(grid, map, a, r, PLACE);
    const auto second = applyNode(grid, map, b, r, PLACE);

    reapplyNode(grid, second, REMOVE);

    const int expected_covered = 5, expected_restored = 5;
    const int restored =
        (grid.cells[10 * grid.size + 10].times_covered == 1) +
        (grid.cells[9 * grid.size + 10].times_covered == 1) +
        (grid.cells[11 * grid.size + 10].times_covered == 1) +
        (grid.cells[10 * grid.size + 9].times_covered == 1) +
        (grid.cells[10 * grid.size + 11].times_covered == 1);

    std::cout << "A(0.5, 0.5), B(1.5, 0.5), r = 1.1, h = 1, remove B\n"
              << "Covered cells: expected " << expected_covered
              << "   Actual: " << grid.covered_cells_count << '\n'
              << "Cells of A with coverage counter 1: expected " << expected_restored
              << "   Actual: " << restored << '\n';
    if (grid.covered_cells_count != expected_covered || restored != expected_restored)
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
