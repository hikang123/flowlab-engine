#include "Graph.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
namespace venueflow {
void Graph::addNode(Node node) {
    if (!std::isfinite(node.x)||!std::isfinite(node.y)) throw std::invalid_argument("bad coordinate");
    if (nodes_.count(node.id)) throw std::invalid_argument("duplicate node");
    adjacency_.emplace(node.id,std::vector<Edge>{});
    nodes_.emplace(node.id,std::move(node));
}
void Graph::addEdge(Edge edge,bool bidirectional) {
    if (!nodes_.count(edge.from)||!nodes_.count(edge.to)) throw std::invalid_argument("unknown edge node");
    if (!std::isfinite(edge.lengthMeters)||!std::isfinite(edge.widthMeters)||edge.lengthMeters<=0||edge.widthMeters<=0)
        throw std::invalid_argument("invalid edge length or width");
    if (!std::isfinite(edge.crowdRatio)||edge.crowdRatio<0||edge.crowdRatio>1)
        throw std::invalid_argument("bad crowd ratio");
    if (edge.from == edge.to) throw std::invalid_argument("self loop is not supported");
    const auto exists = [this](int from, int to) {
        for (const auto& item : adjacency_.at(from)) if (item.to == to) return true;
        return false;
    };
    if (exists(edge.from, edge.to) || (bidirectional && exists(edge.to, edge.from)))
        throw std::invalid_argument("duplicate edge");
    adjacency_.at(edge.from).push_back(edge);
    if (bidirectional) { std::swap(edge.from,edge.to); adjacency_.at(edge.from).push_back(edge); }
}
void Graph::setCrowd(int from,int to,double ratio) {
    if (!std::isfinite(ratio)||ratio<0||ratio>1) throw std::invalid_argument("invalid crowd ratio");
    auto& edges=adjacency_.at(from);
    bool found=false;
    for(auto& edge:edges) if(edge.to==to) {edge.crowdRatio=ratio;found=true;}
    if(!found) throw std::invalid_argument("edge not found");
}
void Graph::setCrowdBothDirections(int from,int to,double ratio) {
    auto has=[](const std::vector<Edge>& es,int dest){for(const auto& e:es)if(e.to==dest)return true;return false;};
    if(!has(neighbors(from),to)||!has(neighbors(to),from))throw std::invalid_argument("not a bidirectional edge");
    setCrowd(from,to,ratio);setCrowd(to,from,ratio);
}
void Graph::setClosed(int from,int to,bool closed) {
    auto& edges=adjacency_.at(from); bool found=false;
    for(auto& e:edges) if(e.to==to){e.closed=closed;found=true;}
    if(!found)throw std::invalid_argument("edge not found");
}
const Node& Graph::node(int id)const{return nodes_.at(id);}
const std::vector<Edge>& Graph::neighbors(int id)const{return adjacency_.at(id);}
std::vector<Node> Graph::allNodes()const{
    std::vector<Node> out;for(const auto& pair:nodes_)out.push_back(pair.second);
    std::sort(out.begin(),out.end(),[](const Node& a,const Node& b){return a.id<b.id;});return out;
}
std::vector<Edge> Graph::allEdges()const{
    std::vector<Edge> out;for(const auto& pair:adjacency_)for(const auto& e:pair.second)out.push_back(e);
    std::sort(out.begin(),out.end(),[](const Edge& a,const Edge& b){return a.from!=b.from?a.from<b.from:a.to<b.to;});return out;
}
std::size_t Graph::edgeCount()const noexcept{size_t n=0;for(const auto& pair:adjacency_)n+=pair.second.size();return n;}
}
