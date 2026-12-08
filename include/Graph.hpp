#pragma once
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
namespace venueflow {
struct Node { int id{}; std::string name; double x{},y{}; };
struct Edge {
    int from{},to{};
    double lengthMeters{},widthMeters{};
    bool accessible{true},closed{false};
    double crowdRatio{0.0};
};
class Graph {
    std::unordered_map<int,Node> nodes_;
    std::unordered_map<int,std::vector<Edge>> adjacency_;
public:
    void addNode(Node node);
    void addEdge(Edge edge,bool bidirectional);
    void setCrowd(int from,int to,double ratio);
    void setCrowdBothDirections(int from,int to,double ratio);
    void setClosed(int from,int to,bool closed);
    const Node& node(int id) const;
    const std::vector<Edge>& neighbors(int id) const;
    std::vector<Node> allNodes() const;
    std::vector<Edge> allEdges() const;
    std::size_t nodeCount() const noexcept { return nodes_.size(); }
    std::size_t edgeCount() const noexcept;
};
}
