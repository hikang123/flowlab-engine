#pragma once
#include "CostStrategy.hpp"
#include "Graph.hpp"
#include <limits>
#include <vector>
namespace venueflow {
struct RouteResult {
    bool found{false};
    std::vector<int> nodes;
    double cost{std::numeric_limits<double>::infinity()};
    double distanceMeters{std::numeric_limits<double>::infinity()};
};
class RoutingEngine {
public:
    RouteResult dijkstra(const Graph& graph, int origin, int destination,
                         const CostStrategy& costStrategy) const;
};
}
