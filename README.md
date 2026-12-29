# FLOWLAB Engine

[Contribute in English](CONTRIBUTING.md) · [Open an issue](https://github.com/hikang123/flowlab-engine/issues/new) · [Browse pull requests](https://github.com/hikang123/flowlab-engine/pulls)

**What happens when a shortcut closes?** Compare two runs of the same synthetic crowd simulation. With 30 people, the first arrival moves from 3 to 5 seconds and the last from 30 to 32 seconds.

![Cumulative arrivals with the shortcut open and closed](arrivals.svg)

### Reproduce the experiment

After the [build](#build-and-run), run from the repository root:

```sh
python3 compare_routes.py build/flowlab_engine
python3 compare_routes.py build/flowlab_engine --people 100 --csv > arrivals.csv
```

The [experiment](compare_routes.py) takes the three-node graph from [run.jsonl](examples/run.jsonl), puts everyone at node 0 and requests trips to node 2. Each run starts a fresh engine. Closing the 2 m direct link leaves a 4 m path via node 1. The open case still allows congestion-aware rerouting. CSV counts include completed trips through each second. Try 1–500 people.

Have another graph that changes the result? [Propose a synthetic test case](https://github.com/hikang123/flowlab-engine/issues/new) with your topology and expected outcome.

## Engine

A C++17 command-line engine for routing and discrete-time flow experiments on synthetic graphs. One process holds one scenario in memory. It reads one JSON request per line from standard input and writes one response per line to standard output.

## Build and run

Install a C++17 compiler, CMake 3.16 or later, and the yyjson development headers and library. The executable links to a separately installed copy of yyjson (MIT license, copyright 2020 YaoYuan). The test runner requires Python 3.8 or later. On macOS with Homebrew:

```sh
brew install cmake yyjson
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix yyjson)"
cmake --build build
(cd build && ctest --output-on-failure)
./build/flowlab_engine < examples/run.jsonl
```

On other systems, point CMAKE_PREFIX_PATH at the yyjson installation if CMake cannot locate it. Use -DBUILD_TESTING=OFF for a build without Python. The executable needs no service, network connection or external scenario files. Redirect the example into a fresh process to replay it.

## Example and measured results

The [six-line example](examples/run.jsonl) initializes five people on a three-node network. The shortest route follows nodes 0 and 2 over two metres. Requiring accessible edges selects nodes 0, 1 and 2 over four metres. Three people request trips. After one second one person is in transit. A 60-second forecast completes all three trips and leaves the live clock at second one.

The integration test passed with Apple Clang 21, CMake 4.4.4, macOS SDK 26.5 and yyjson 0.12.0. Its 21 responses also matched a separately built reference on the same synthetic input after omitting the top-level planning fields `expected_daily_visitors` and `visitor_count_source` from reference state responses. The comparison covers route selection, capacity, load-driven rerouting, forecasting, replay, correction, closures, duplicate commands and request rejection. The initial local configuration with SDK 27.0 failed during CMake's compiler probe because the linker rejected an SDK architecture. Selecting the installed 26.5 SDK with CMAKE_OSX_SYSROOT allowed both builds to pass.

The coefficients are assumptions for synthetic experiments. Real-world predictive accuracy, operational safety and runtime performance remain unverified. Forecasts include only queued and scheduled trips.

See [architecture and equations](ARCHITECTURE.md) for protocol semantics, assumptions and development scope.
