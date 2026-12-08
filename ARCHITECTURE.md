# Computation and state

## Graph and routing

Graph owns nodes and directed adjacency lists. Coordinates are descriptive. Each edge supplies its own positive length and width. Inserting a bidirectional edge creates two directed records. Unknown endpoints, loops and duplicate directed links are rejected.

RoutingEngine uses Dijkstra's algorithm with a minimum priority queue of (cost, node ID) pairs. Relaxation saves both the predecessor and the physical length of the winning edge. The reconstructed route reports the sum of policy costs and the sum of lengths separately. Unreachable results have an empty path. The CLI returns null for their distance.

CostStrategy defines three policies. Shortest minimizes length. Accessible minimizes length over edges flagged accessible. CrowdAvoid assigns length × (1 + 2.4 × load). Each policy excludes closed edges. The CLI route query selects shortest or accessible. Moving packets select CrowdAvoid, including when accessible options exist.

## Simulation clock

A section holds idle population and an uncertainty variance, initially 400. A packet represents people sharing an origin position, destination and remaining edge travel time. Each tick advances the clock one second, admits scheduled demand, finishes completed traversals and routes waiting packets. The two directions of a link share an integer admission budget of floor(previous fractional credit + 1.2 × width). Only the fractional remainder carries forward. Packet iteration order determines who receives scarce capacity.

Admission fixes the traversal duration at max(1, ceil(length / (1.2 × (1 − 0.45 × load)))). All assignments in a tick use the preceding load. The next load is min(0.95, offered people / (1.2 × width)), shared across both directions. Offered people include those who waited. This ratio is dimensionless. Variance increases by 0.04 per tick. Idle and packet counts together conserve initial population plus admissions minus departures. Active trip counts plus completed trips equal cumulative trips.

## Corrections and forecasts

An observation supplies a section, timestamp, count estimate and lower and upper bounds. The engine accepts increasing observation times within 120 seconds. Observation variance is the squared interval half-width plus 0.25 times age in seconds. Gain is the smaller of 0.5 and section variance divided by total section and observation variance. A rounded gain-weighted residual redistributes idle people within available bounds. Positive adjustments draw from other sections without recent observations. Negative adjustments go to the other section with greatest variance. Current waiting packets count toward stationary occupancy. In-transit packets retain their trips. Reported ranges use twice the square root of section variance and are uncalibrated.

Forecast advances a copy for 60, 300 or 900 seconds with queued and scheduled demand. The live state and clock remain available for further commands. Snapshots serialize configuration, population, packets, edge state, credits and the command journal for restore into an initialized process.

## Input and limits

Use the envelope and field types in the executable example. Protocol version is 1 and the event identifier is demo. Initialization requires nodes, edges, seed and a caller-supplied 64-character lowercase hexadecimal input identifier. The engine checks its syntax. The seed is echoed and the model uses deterministic updates. The optional scheduled_demands array contains a second and a demand object. Demand accepts from, to, persons, command_id and optional external. External demand adds population at the source before reserving a trip.

Commands include health, initialize, state, route, step, apply_demand, apply_departure, set_closure, apply_observation_correction, forecast, snapshot, restore and shutdown. Each request uses a candidate engine state and commits it on success. Recent request IDs cache successful responses. Persistent scenario command IDs detect conflicting changes. Bounds include 128 nodes, 512 bidirectional links, 4,096 scheduled demands, 4,096 journal entries and 259,200 simulated seconds.

## Limitations and next work

Width, speed, congestion and uncertainty coefficients are modeling assumptions. The engine has no measured calibration, sensor ingestion, geometric collision model or operational safety validation. A closure affects future entries while admitted packets finish their traversal. The forecast has no source of unannounced demand. Future work includes testing boundary-sized scenarios and measuring sensitivity to capacity and cost coefficients. Runtime and predictive accuracy benchmarks remain open.
