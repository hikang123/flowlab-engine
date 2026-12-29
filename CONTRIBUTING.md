# Contributing to FLOWLAB Engine

We welcome questions, documentation fixes, test cases and focused code changes. Please use English for issues, pull requests and review discussions. Short, plain sentences are welcome.

## Start here

Follow the README build instructions. Try changing the number of travelers in the shortcut experiment and compare the arrival times.

## Report a problem or propose an idea

[Open an issue](https://github.com/hikang123/flowlab-engine/issues/new) with a short title. Include a synthetic graph, commands, compiler version, and expected and observed results with units. Explain any changes to route cost, distance, load, occupancy or replay behavior. Keep credentials, personal details and customer data out of public reports.

## Submit a pull request

1. Fork the repository, clone your fork and create a branch with `git switch -c improve-example`.
2. Make one focused change. Add a regression case for a behavior change and update any affected examples.
3. Run these checks from the repository root. Mention any you could not run and why.

```sh
cmake --build build
(cd build && ctest --output-on-failure)
python3 compare_routes.py build/flowlab_engine --people 30
```

4. Review your diff, commit the relevant files and push your branch to your fork.
5. [Open a pull request](https://github.com/hikang123/flowlab-engine/compare) against `main`. Explain the problem, the change and how someone else can verify it. Link any related issue.
