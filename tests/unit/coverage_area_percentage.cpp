#include <iostream>
#include <iomanip>
#include "../../nodes_placement.h"

int main()
{
    const Map map{8, {}};
    NodesPlacementParams params;
    params.n = 1;
    params.r = 2.2;
    params.h = 2;
    params.iterations = 0;
    params.seed = 1;

    // The disk contains 12 cell centers; an optimal node covers 5.
    const double expected_D = 48;
    const double expected_area = 20;
    const double expected_percent = 100.0 * 20 / 48;

    const NodesPlacementResult result = placeNodes(map, params);

    std::cout << "D = 8, n = 1, r = 2.2, h = 2, no obstacles, iterations = 0\n"
              << std::setprecision(10)
              << "Area D: expected " << expected_D
              << "   Actual: " << result.D_area << '\n'
              << "Covered area: expected " << expected_area
              << "   Actual: " << result.covered_area << '\n'
              << "Coverage (%): expected " << expected_percent
              << "   Actual: " << result.percent_of_D << '\n';
    if (result.D_area != expected_D || result.covered_area != expected_area ||
        !(std::abs(result.percent_of_D - expected_percent) < 1e-9))
    {
        std::cout << "FAIL\n";
        return 1;
    }
    std::cout << "PASS\n";
    return 0;
}
