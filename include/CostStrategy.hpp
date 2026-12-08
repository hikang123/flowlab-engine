#pragma once
#include "Graph.hpp"
#include <memory>
namespace venueflow {
enum class RouteMode { Shortest,CrowdAvoid,Accessible };
class CostStrategy {
public:
    virtual ~CostStrategy()=default;
    virtual double cost(const Edge& edge)const=0;
};
class ShortestCost final:public CostStrategy {
public: double cost(const Edge& edge)const override;
};
class CrowdAvoidCost final:public CostStrategy {
public: double cost(const Edge& edge)const override;
};
class AccessibleCost final:public CostStrategy {
public: double cost(const Edge& edge)const override;
};
std::unique_ptr<CostStrategy> createCostStrategy(RouteMode mode);
}
