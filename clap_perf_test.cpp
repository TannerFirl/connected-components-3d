// Minimal standalone benchmark harness for cc3d::set_run_voxels.
//
// This isolates the exact function touched by commit "perf: avoid
// unnecessary vector copy in set_run_voxels" (cc3d/cc3d_graphs.hpp) and
// calls it directly and repeatedly with a large, fixed, deterministic
// run list, timing only the calls themselves. This avoids diluting the
// measured effect with unrelated Python/Cython call overhead, which is
// what made the original commit's own microbenchmark (via cc3d.draw())
// noise-level.
//
// Build (identical before/after the optimization commit):
//   g++ -std=c++17 -O3 -I cc3d clap_perf_test.cpp -o clap_perf_test
//
// Output: a single line "PERF_TIME_SEC=<float seconds>"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>
#include <utility>

#include "cc3d_graphs.hpp"

int main() {
	// Fixed, deterministic input: a buffer of ~2,000,000 voxels split
	// into a run list of ~1,000,000 alternating runs of length 2, so
	// the runs vector itself is large (mirrors the scenario described
	// in the optimization commit: draw() called with run lists
	// containing hundreds of thousands to low millions of entries).
	const size_t num_runs = 1'000'000;
	const size_t voxels = num_runs * 2;

	std::vector<std::pair<size_t, size_t>> runs;
	runs.reserve(num_runs);
	for (size_t i = 0; i < num_runs; i++) {
		runs.push_back(std::pair<size_t, size_t>(2 * i, 2 * i + 2));
	}

	std::vector<uint32_t> labels(voxels, 0);

	// Enough repetitions to get a solidly measurable duration and to
	// make the per-call vector copy (the thing being optimized) show
	// up clearly rather than being swamped by process startup costs.
	const int iterations = 300;

	auto t0 = std::chrono::steady_clock::now();
	for (int it = 0; it < iterations; it++) {
		cc3d::set_run_voxels<uint32_t>(
			static_cast<uint32_t>(it + 1), runs, labels.data(), voxels
		);
	}
	auto t1 = std::chrono::steady_clock::now();

	// Prevent the compiler from optimizing away the loop by using the
	// result in a trivial, cheap way.
	volatile uint32_t sink = labels[voxels - 1];
	(void)sink;

	double seconds = std::chrono::duration<double>(t1 - t0).count();
	std::printf("PERF_TIME_SEC=%.6f\n", seconds);
	return 0;
}
