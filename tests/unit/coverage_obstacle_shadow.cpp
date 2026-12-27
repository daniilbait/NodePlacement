#include <iostream>
#include "../../coverage.h"

int main()
{
    const Map map{20, {makeRect(0, 0, 0.5, 6, 0)}};
    Grid grid = buildGrid(map, 1);
    const Point node{-1.5, 0.5};
    const double r = 4;
    const bool expected_coverable = true;
    const int expected_behind = 0, expected_front = 1;

    applyNode(grid, map, node, r, PLACE);

    const Cell& behind = grid.cells[11 * grid.size + 10];
    const Cell& front = grid.cells[9 * grid.size + 10];
    std::cout << "Node(-1.5, 0.5), r = 4, h = 1\n"
              << "Wall: center (0, 0), width 0.5, height 6, angle 0\n"
              << std::boolalpha
              << "Cell (1.5, 0.5) coverable: expected " << expected_coverable
              << "   Actual: " << behind.is_coverable << '\n'
              << "Cell (1.5, 0.5) coverage counter: expected " << expected_behind
              << "   Actual: " << behind.times_covered << '\n'
              << "Cell (-0.5, 0.5) coverage counter: expected " << expected_front
              << "   Actual: " << front.times_covered << '\n';
    if (behind.is_coverable != expected_coverable ||
        behind.times_covered != expected_behind || front.times_covered != expected_front)
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
