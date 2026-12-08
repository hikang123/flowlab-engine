#include "RoutingEngine.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <queue>
#include <stdexcept>
#include <unordered_map>
#include <utility>
namespace venueflow {
RouteResult RoutingEngine::dijkstra(const Graph& graph, int origin, int destination,
                                    const CostStrategy& strategy) const {
    graph.node(origin); graph.node(destination);
    using State = std::pair<double,int>;
    std::priority_queue<State,std::vector<State>,std::greater<State>> pq;
    std::unordered_map<int,double> distances;
    std::unordered_map<int,int> previous;
    std::unordered_map<int,double> previousLength;
    distances[origin]=0.0;
    pq.push({0.0, origin});
    while (!pq.empty()) {
        const auto [currentCost, node] = pq.top(); pq.pop();
        if (currentCost > distances[node]) continue;
        if (node == destination) break;
        for (const auto& edge : graph.neighbors(node)) {
            const double edgeCost = strategy.cost(edge);
            if (!std::isfinite(edgeCost)) continue;
            if (edgeCost < 0) throw std::invalid_argument("negative edge cost not allowed");
            const double candidate = currentCost + edgeCost;
            if (!distances.count(edge.to) || candidate < distances[edge.to]) {
                distances[edge.to]=candidate;
                previous[edge.to]=node;
                previousLength[edge.to]=edge.lengthMeters;
                pq.push({candidate,edge.to});
            }
        }
    }
    if (!distances.count(destination)) return {};
    RouteResult result; result.found=true; result.cost=distances[destination]; result.distanceMeters=0;
    for (int v=destination; v!=origin; v=previous.at(v)) {
        result.nodes.push_back(v);
        result.distanceMeters += previousLength.at(v);
    }
    result.nodes.push_back(origin);
    std::reverse(result.nodes.begin(),result.nodes.end());
    return result;
}
}
