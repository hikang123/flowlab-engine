#include "json.hpp"
#include "Graph.hpp"
#include "RoutingEngine.hpp"
#include "CostStrategy.hpp"
#include <iostream>
#include <algorithm>
#include <numeric>
#include <set>
using live::Json; using live::obj;
struct Section { int id{},idle{},lastObserved{-1}; double variance{400}; };
struct Packet {int node{},destination{},count{},next{-1},remaining{};};
struct Engine {
 venueflow::Graph graph; Json config; std::map<int,Section> sections;
 std::vector<Packet> packets; std::map<std::pair<int,int>,double> credit;
 int time{},initial{},externalIn{},externalOut{},trips{},arrived{}; bool initialized{};
 std::string inputHash; std::map<std::string,std::string> applied;
 static std::pair<int,int> key(int a,int b){return {std::min(a,b),std::max(a,b)};}
 int stationary(int id)const{int n=sections.at(id).idle;for(auto&p:packets)if(!p.remaining&&p.node==id)n+=p.count;return n;}
 int transit()const{int n=0;for(auto&p:packets)if(p.remaining)n+=p.count;return n;}
 void invariant()const{
  long long n=0,activeTrips=0;for(auto&[id,s]:sections){if(s.idle<0||!std::isfinite(s.variance)||s.variance<0)throw std::runtime_error("negative state");n+=s.idle;}
  for(auto&p:packets){if(p.count<=0||p.remaining<0||!sections.count(p.node)||!sections.count(p.destination)|| (p.remaining&&!sections.count(p.next)))throw std::runtime_error("invalid packet");n+=p.count;activeTrips+=p.count;
   if(p.node==p.destination||(!p.remaining&&p.next!=-1))throw std::runtime_error("invalid packet position");
  }
  if(activeTrips+arrived!=trips)throw std::runtime_error("trip conservation failure");
  if(n>1000000)throw std::runtime_error("population limit");
  if(n!=initial+externalIn-externalOut)throw std::runtime_error("conservation failure");
 }
 void initialize(const Json& p){
  if(initialized)throw std::invalid_argument("already initialized");
  config=p; inputHash=p.at("input_hash").str();if(inputHash.size()!=64||!std::all_of(inputHash.begin(),inputHash.end(),[](unsigned char c){return (c>='0'&&c<='9')||(c>='a'&&c<='f');}))throw std::invalid_argument("input hash required");
  if(p.at("nodes").array().size()>128||p.at("nodes").array().empty())throw std::invalid_argument("node limit");
  for(auto&n:p.at("nodes").array()){
   int id=n.at("id").integer(0,10000),count=n.at("initial_persons").integer(0,100000);
   graph.addNode({id,n.at("name").str(),n.at("x_m").num(),n.at("y_m").num()});sections.emplace(id,Section{id,count,-1,400});initial+=count;
  }
  if(initial>1000000||p.at("edges").array().size()>512)throw std::invalid_argument("scenario limit");
  for(auto&e:p.at("edges").array()){
   int a=e.at("from").integer(),b=e.at("to").integer();double length=e.at("length_m").num(),width=e.at("width_m").num();
   if(length<1||length>10000||width<.1||width>50)throw std::invalid_argument("edge bounds");
   graph.addEdge({a,b,length,width,e.at("accessible").boolean(),false,0},true);credit[key(a,b)]=0;
  }
  if(p.has("expected_daily_visitors"))p.at("expected_daily_visitors").integer(0,100000000);
  if(p.has("scheduled_demands")){
   std::set<std::string> ids;
   if(p.at("scheduled_demands").array().size()>4096)throw std::invalid_argument("schedule limit");
   for(auto& scheduled:p.at("scheduled_demands").array()){
    scheduled.at("second").integer(1,259200);auto& d=scheduled.at("demand");
    int from=d.at("from").integer(),to=d.at("to").integer();d.at("persons").integer(1,100000);
    auto id=d.at("command_id").str();if(id.empty()||id.size()>128||!ids.insert(id).second||from==to||!sections.count(from)||!sections.count(to))throw std::invalid_argument("invalid scheduled demand");
    if(d.has("external"))d.at("external").boolean();
   }
  }
  initialized=true;invariant();
 }
 bool once(const Json&p,const std::string&op){
  auto id=p.at("command_id").str();if(id.empty()||id.size()>128)throw std::invalid_argument("command id required");
  auto payload=op+p.dump();auto it=applied.find(id);
  if(it!=applied.end()){if(it->second!=payload)throw std::invalid_argument("ID_CONFLICT");return false;}
  if(applied.size()>=4096)throw std::invalid_argument("command journal full; checkpoint event segment required");
  applied.emplace(id,payload);return true;
 }
 void demand(const Json&p){
  if(!once(p,"demand"))return;
  int a=p.at("from").integer(),b=p.at("to").integer(),n=p.at("persons").integer(1,100000);
  if(a==b||!sections.count(a)||!sections.count(b))throw std::invalid_argument("invalid demand nodes");
  bool ext=p.has("external")&&p.at("external").boolean();
  if(ext){if(initial+externalIn-externalOut+n>1000000)throw std::invalid_argument("population limit");sections.at(a).idle+=n;externalIn+=n;}
  if(sections.at(a).idle<n)throw std::invalid_argument("insufficient source occupancy");
  if(trips>100000000-n)throw std::invalid_argument("trip count limit");
  sections.at(a).idle-=n;packets.push_back({a,b,n,-1,0});trips+=n;
 }
 void departure(const Json&p){
  if(!once(p,"departure"))return;
  int id=p.at("section_id").integer(),n=p.at("persons").integer(1,100000);
  if(!sections.count(id)||sections.at(id).idle<n)throw std::invalid_argument("insufficient unreserved occupancy for departure");
  sections.at(id).idle-=n;externalOut+=n;invariant();
 }
 void step(){
  if(time>=86400*3)throw std::invalid_argument("scenario time limit");++time;
  if(config.has("scheduled_demands")){for(auto&d:config.at("scheduled_demands").array())if(d.at("second").integer()==time)demand(d.at("demand"));}
  std::vector<Packet> next;
  for(auto p:packets){if(p.remaining&&--p.remaining==0){p.node=p.next;p.next=-1;if(p.node==p.destination){sections.at(p.node).idle+=p.count;arrived+=p.count;continue;}}next.push_back(p);}packets=std::move(next);
  std::map<std::pair<int,int>,int> budget,used,offered;
  for(auto&e:graph.allEdges())if(e.from<e.to){auto k=key(e.from,e.to);double c=credit[k]+e.widthMeters*1.2;budget[k]=int(c);credit[k]=c-std::floor(c);}
  std::vector<Packet> out;venueflow::RoutingEngine router;venueflow::CrowdAvoidCost policy;
  for(auto p:packets){
   if(p.remaining){out.push_back(p);continue;}
   auto route=router.dijkstra(graph,p.node,p.destination,policy);
   if(!route.found){out.push_back(p);continue;}
   int to=route.nodes.at(1);auto k=key(p.node,to);offered[k]+=p.count;
   int take=std::min(p.count,budget[k]);budget[k]-=take;used[k]+=take;
   if(take){auto es=graph.neighbors(p.node);auto e=std::find_if(es.begin(),es.end(),[&](auto&e){return e.to==to;});
    int duration=std::max(1,int(std::ceil(e->lengthMeters/(1.2*(1-.45*e->crowdRatio)))));
    out.push_back({p.node,p.destination,take,to,duration});p.count-=take;
   }if(p.count)out.push_back(p);
  }
  packets=std::move(out);
  for(auto&e:graph.allEdges())graph.setCrowd(e.from,e.to,std::min(.95,offered[key(e.from,e.to)]/(e.widthMeters*1.2)));
  for(auto&[id,s]:sections)s.variance+=.04;
  invariant();
 }
 Json correct(const Json&p){
  if(!once(p,"correction"))return obj({{"duplicate",true}});
  int id=p.at("section_id").integer(),observed=p.at("observed_second").integer();
  if(observed>time||time-observed>120)throw std::invalid_argument("observation outside 120s window");
  auto&s=sections.at(id);if(observed<=s.lastObserved)throw std::invalid_argument("out-of-order observation");
  double y=p.at("estimate_count").num(),lo=p.at("lower_bound").num(),hi=p.at("upper_bound").num();
  if(lo<0||lo>y||y>hi||hi>100000||hi<=lo)throw std::invalid_argument("invalid bounds");
  int before=stationary(id);double rv=std::pow((hi-lo)/2,2)+.25*(time-observed);double gain=std::min(.5,s.variance/(s.variance+rv));
  int delta=int(std::round(gain*(y-before)));int donors=0;for(auto&[j,x]:sections)if(j!=id&&(x.lastObserved<0||time-x.lastObserved>120))donors+=x.idle;
  delta=std::max(-s.idle,std::min(delta,donors));int left=std::abs(delta);
  if(delta>0){
   for(auto&[j,x]:sections)if(j!=id&&left&&(x.lastObserved<0||time-x.lastObserved>120)){int take=std::min(left,x.idle);x.idle-=take;left-=take;x.variance+=take;}
   s.idle+=delta;
  }else if(delta<0){
   auto it=std::max_element(sections.begin(),sections.end(),[&](auto&a,auto&b){return (a.first==id?-1:a.second.variance)<(b.first==id?-1:b.second.variance);});
   if(it==sections.end()||it->first==id)throw std::invalid_argument("no redistribution target");
   s.idle+=delta;it->second.idle-=delta;it->second.variance-=delta;
  }
  s.variance=std::max(1.,(1-gain)*s.variance);s.lastObserved=observed;invariant();
  return obj({{"prediction",before},{"reported_observation",y},{"corrected_estimate",stationary(id)},{"redistributed_persons",delta},{"gain_assumption",gain},{"algorithm","bounded_gain_conservative_redistribution_v1"}});
 }
 Json snapshot()const{
  Json::Array ss,ps,es,cs;for(auto&[id,s]:sections)ss.push_back(obj({{"id",id},{"idle",s.idle},{"variance",s.variance},{"last_observed",s.lastObserved}}));
  for(auto&p:packets)ps.push_back(obj({{"node",p.node},{"destination",p.destination},{"count",p.count},{"next",p.next},{"remaining",p.remaining}}));
  for(auto&e:graph.allEdges())es.push_back(obj({{"from",e.from},{"to",e.to},{"closed",e.closed},{"load",e.crowdRatio}}));
  for(auto&[k,c]:credit)cs.push_back(Json::Array{Json(k.first),Json(k.second),Json(c)});
  Json::Object ap;for(auto&[k,v]:applied)ap[k]=v;
  return obj({{"model_version","live-0.1"},{"config",config},{"second",time},{"sections",ss},{"packets",ps},{"edges",es},{"credit",cs},{"external_in",externalIn},{"external_out",externalOut},{"trip_count",trips},{"arrived",arrived},{"applied",ap}});
 }
 void restore(const Json&p){
  if(p.at("model_version").str()!="live-0.1")throw std::invalid_argument("snapshot model mismatch");
  Engine x;x.initialize(p.at("config"));x.time=p.at("second").integer(0,259200);x.externalIn=p.at("external_in").integer(0,1000000000);x.externalOut=p.at("external_out").integer(0,1000000000);x.trips=p.at("trip_count").integer(0,100000000);x.arrived=p.at("arrived").integer(0,x.trips);
  std::set<int> seen;
  for(auto&j:p.at("sections").array()){int id=j.at("id").integer();if(!seen.insert(id).second)throw std::invalid_argument("duplicate section");auto&s=x.sections.at(id);s.idle=j.at("idle").integer();s.variance=j.at("variance").num();s.lastObserved=j.at("last_observed").integer(-1,x.time);}
  if(seen.size()!=x.sections.size())throw std::invalid_argument("incomplete sections");
  if(p.at("packets").array().size()>100000)throw std::invalid_argument("packet limit");
  for(auto&j:p.at("packets").array()){
   Packet q{j.at("node").integer(),j.at("destination").integer(),j.at("count").integer(1),j.at("next").integer(-1,10000),j.at("remaining").integer(0,20000)};
   if(q.remaining){auto&es=x.graph.neighbors(q.node);if(std::none_of(es.begin(),es.end(),[&](auto&e){return e.to==q.next;}))throw std::invalid_argument("invalid transit edge");}x.packets.push_back(q);
  }
  std::set<std::pair<int,int>> edgeSeen;
  for(auto&j:p.at("edges").array()){int a=j.at("from").integer(),b=j.at("to").integer();if(!edgeSeen.emplace(a,b).second)throw std::invalid_argument("duplicate edge");x.graph.setClosed(a,b,j.at("closed").boolean());x.graph.setCrowd(a,b,j.at("load").num());}
  if(edgeSeen.size()!=x.graph.edgeCount())throw std::invalid_argument("incomplete edges");
  for(auto&e:x.graph.allEdges()){auto&reverse=x.graph.neighbors(e.to);auto r=std::find_if(reverse.begin(),reverse.end(),[&](auto&v){return v.to==e.from;});if(r==reverse.end()||r->closed!=e.closed||r->crowdRatio!=e.crowdRatio)throw std::invalid_argument("asymmetric edge state");}
  std::set<std::pair<int,int>> creditSeen;
  for(auto&j:p.at("credit").array()){auto a=j.array();auto k=key(a.at(0).integer(),a.at(1).integer());double c=a.at(2).num();if(!x.credit.count(k)||c<0||c>=1||!creditSeen.insert(k).second)throw std::invalid_argument("invalid credit");x.credit[k]=c;}
  if(creditSeen.size()!=x.credit.size())throw std::invalid_argument("incomplete credit");
  for(auto&[k,v]:std::get<Json::Object>(p.at("applied").v))x.applied[k]=v.str();
  if(x.applied.size()>4096)throw std::invalid_argument("journal limit");x.invariant();*this=std::move(x);
 }
 Json state()const{
  Json::Array nodes,edges;
  for(auto&n:config.at("nodes").array()){int id=n.at("id").integer();auto&s=sections.at(id);double spread=2*std::sqrt(s.variance);int count=stationary(id);Json v=n;v["estimate_persons"]=count;v["lower_bound"]=std::max(0.,count-spread);v["upper_bound"]=count+spread;v["last_observed_second"]=s.lastObserved;v["basis"]=s.lastObserved<0?"prediction":"corrected_estimate";nodes.push_back(v);}
  for(auto&e:graph.allEdges())if(e.from<e.to)edges.push_back(obj({{"from",e.from},{"to",e.to},{"length_m",e.lengthMeters},{"accessible",e.accessible},{"closed",e.closed}}));
  return obj({{"event_id","demo"},{"model_version","live-0.1"},{"input_hash",inputHash},{"seed",config.at("seed")},{"synthetic",true},{"operational",false},{"second",time},{"estimated_onsite_persons",initial+externalIn-externalOut},{"in_transit_persons",transit()},{"cumulative_trips",trips},{"completed_trips",arrived},{"uncertainty_kind","assumption_based_range_not_calibrated_confidence"},{"sections",nodes},{"edges",edges}});
 }
 Json handle(const std::string&op,const Json&p){
  if(op=="initialize"){initialize(p);return state();}
  if(op=="health")return obj({{"initialized",initialized},{"model_version","live-0.1"}});
  if(!initialized)throw std::invalid_argument("NOT_INITIALIZED");
  if(op=="step"){step();return state();}
  if(op=="state")return state();
  if(op=="snapshot")return snapshot();
  if(op=="restore"){restore(p);return state();}
  if(op=="apply_departure"){departure(p);return state();}
  if(op=="apply_demand"){demand(p);invariant();return state();}
  if(op=="apply_observation_correction")return correct(p);
  if(op=="set_closure"){
   if(once(p,"closure")){int a=p.at("from").integer(),b=p.at("to").integer();bool closed=p.at("closed").boolean();graph.setClosed(a,b,closed);graph.setClosed(b,a,closed);}return state();
  }
  if(op=="route"){
   auto policy=venueflow::createCostStrategy(p.at("accessible").boolean()?venueflow::RouteMode::Accessible:venueflow::RouteMode::Shortest);
   auto r=venueflow::RoutingEngine{}.dijkstra(graph,p.at("from").integer(),p.at("to").integer(),*policy);Json::Array ns;for(auto n:r.nodes)ns.push_back(n);
   return obj({{"found",r.found},{"nodes",ns},{"distance_m",r.found?Json(r.distanceMeters):Json()},{"synthetic",true}});
  }
  if(op=="forecast"){
   int h=p.at("horizon_seconds").integer();if(h!=60&&h!=300&&h!=900)throw std::invalid_argument("invalid horizon");
   Engine clone=*this;for(int i=0;i<h;++i)clone.step();auto result=clone.state();result["basis"]="prediction";result["base_second"]=time;result["horizon_seconds"]=h;result["demand_assumption"]="queued_and_scheduled_trips_no_unannounced_arrivals";return result;
  }
  throw std::invalid_argument("UNKNOWN_OPERATION");
 }
};
bool readRequest(std::string& line,bool& oversized){
 line.clear();oversized=false;bool any=false;char c;
 while(std::cin.get(c)){any=true;if(c=='\n')return true;if(line.size()<2000000)line.push_back(c);else oversized=true;}
 return any;
}
int main(){
 Engine engine;std::string line;std::map<std::string,std::pair<std::string,Json>> recent;
 bool oversized=false;
 while(readRequest(line,oversized)){
  Json id;Json response;
  try{
   if(oversized)throw std::invalid_argument("request too large");auto q=Json::parse(line);id=q.at("request_id");auto rid=id.str();
   if(rid.empty()||rid.size()>128||q.at("protocol_version").integer()!=1||q.at("event_id").str()!="demo")throw std::invalid_argument("protocol envelope");
   auto op=q.at("operation").str();auto canonical=q.dump();auto prior=recent.find(rid);
   if(prior!=recent.end()){if(prior->second.first!=canonical)throw std::invalid_argument("ID_CONFLICT");std::cout<<prior->second.second.dump()<<std::endl;continue;}
   if(op=="shutdown"){std::cout<<obj({{"protocol_version",1},{"request_id",id},{"ok",true},{"result",obj({{"stopped",true}})}}).dump()<<std::endl;break;}
   Engine candidate=engine;auto result=candidate.handle(op,q.at("params"));engine=std::move(candidate);
   response=obj({{"protocol_version",1},{"request_id",id},{"ok",true},{"result",result}});
   if(recent.size()>256)recent.clear();recent[rid]={canonical,response};
  }catch(const std::exception&e){response=obj({{"protocol_version",1},{"request_id",id},{"ok",false},{"error",obj({{"code","INVALID_REQUEST"},{"message",std::string(e.what())}})}});}
  std::cout<<response.dump()<<std::endl;
 }
}
