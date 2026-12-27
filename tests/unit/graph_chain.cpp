#include <iostream>
#include "../../placement.h"

int main()
{
    const std::vector<std::vector<int>> graph{{1}, {0, 2}, {1}};
    std::vector<char> visited(graph.size());
    std::vector<int> node_inds(graph.size());
    const bool expected = true;

    const bool actual = isGraphConnected(graph, visited, node_inds);

    std::cout << "Graph: three nodes, links 0-1 and 1-2\n"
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
