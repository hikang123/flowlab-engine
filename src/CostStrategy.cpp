#include "CostStrategy.hpp"
#include <limits>
#include <memory>
namespace venueflow {
double ShortestCost::cost(const Edge& edge) const {
    return edge.closed ? std::numeric_limits<double>::infinity() : edge.lengthMeters;
}
double CrowdAvoidCost::cost(const Edge& edge) const {
    if (edge.closed) return std::numeric_limits<double>::infinity();
    return edge.lengthMeters * (1.0 + 2.4 * edge.crowdRatio);
}
double AccessibleCost::cost(const Edge& edge) const {
    return (edge.closed || !edge.accessible)
        ? std::numeric_limits<double>::infinity() : edge.lengthMeters;
}
std::unique_ptr<CostStrategy> createCostStrategy(RouteMode mode) {
    switch (mode) {
        case RouteMode::Shortest: return std::make_unique<ShortestCost>();
        case RouteMode::CrowdAvoid: return std::make_unique<CrowdAvoidCost>();
        case RouteMode::Accessible: return std::make_unique<AccessibleCost>();
    }
    return std::make_unique<ShortestCost>();
}
}
