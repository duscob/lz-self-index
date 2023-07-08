//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 1/18/21.
//

#include <string>
#include <vector>
#include <iostream>
#include <memory>
#include <sys/stat.h>

#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include "../lzi_lib/src/static_selfindex.h"

DEFINE_string(data, "", "Data file. (MANDATORY)");

void SetupDefaultCounters(benchmark::State &t_state) {
  t_state.counters["n"] = 0;
  t_state.counters["z"] = 0;
  t_state.counters["s"] = 0;
  t_state.counters["r'"] = 0;
  t_state.counters["mr'"] = 0;
}

// Benchmark Warm-up
static void BM_WarmUp(benchmark::State &t_state) {
  for (auto _ : t_state) {
    std::vector<int> empty_vector(1000000, 0);
  }

  SetupDefaultCounters(t_state);
}
BENCHMARK(BM_WarmUp);

auto BM_BuildLZIndex = [](
    benchmark::State &t_state, const auto &t_data_path, auto br, auto bs, auto ss, const auto &t_idx_fn) {
  std::size_t n;

  for (auto _ : t_state) {
    std::unique_ptr<lz77index::static_selfindex> idx
        (lz77index::static_selfindex_lz77::build((char *) t_data_path.c_str(), (char *) t_idx_fn.c_str(), br, bs, ss));
    n = idx->length();
  }

  SetupDefaultCounters(t_state);
  t_state.counters["n"] = n;
};

auto BM_BuildLZEndIndex = [](
    benchmark::State &t_state, const auto &t_data_path, auto br, auto bs, auto ss, const auto &t_idx_fn) {
  std::size_t n;

  for (auto _ : t_state) {
    std::unique_ptr<lz77index::static_selfindex> idx
        (lz77index::static_selfindex_lzend::build((char *) t_data_path.c_str(), (char *) t_idx_fn.c_str(), br, bs, ss));
    n = idx->length();
  }

  SetupDefaultCounters(t_state);
  t_state.counters["n"] = n;
};

inline bool file_exists(const std::string &name);

int main(int argc, char **argv) {
  gflags::SetUsageMessage("This program calculates the ri items for the given text.");
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_data.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  const std::string data_path = FLAGS_data;
  const std::string data_filename = data_path.substr(data_path.find_last_of("/\\") + 1);
  std::string lz_idx_fn = "lzi_" + data_filename;
  std::string lze_idx_fn = "lzei_" + data_filename;

  unsigned char br = 0;
  unsigned char bs = 0;
  unsigned char ss = 0;

  if (!file_exists(lz_idx_fn)) {
    benchmark::RegisterBenchmark("BuildLZIndex", BM_BuildLZIndex, data_path, br, bs, ss, lz_idx_fn);
  }

  if (!file_exists(lze_idx_fn)) {
    benchmark::RegisterBenchmark("BuildLZEndIndex", BM_BuildLZEndIndex, data_path, br, bs, ss, lze_idx_fn);
  }

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}

inline bool file_exists(const std::string &name) {
  struct stat buffer;
  return (stat(name.c_str(), &buffer) == 0);
}
