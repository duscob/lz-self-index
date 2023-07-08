//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 1/18/21.
//

#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <sys/stat.h>
#include <memory>

#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include "../lzi_lib/src/static_selfindex.h"

DEFINE_string(patterns, "", "Patterns file. (MANDATORY)");
DEFINE_string(data_dir, "./", "Data directory.");
DEFINE_string(data_name, "data", "Data file basename.");
DEFINE_bool(print_result, false, "Execute benchmark that print results per index.");

void SetupDefaultCounters(benchmark::State &t_state) {
  t_state.counters["Collection_Size(bytes)"] = 0;
  t_state.counters["Size(bytes)"] = 0;
  t_state.counters["Bits_x_Symbol"] = 0;
  t_state.counters["Patterns"] = 0;
  t_state.counters["Time_x_Pattern"] = 0;
  t_state.counters["Occurrences"] = 0;
  t_state.counters["Time_x_Occurrence"] = 0;
}

// Benchmark Warm-up
static void BM_WarmUp(benchmark::State &_state) {
  for (auto _ : _state) {
    std::vector<int> empty_vector(1000000, 0);
  }

  SetupDefaultCounters(_state);
}
BENCHMARK(BM_WarmUp);

auto BM_QueryLocate = [](benchmark::State &t_state, const auto &t_idx, const auto &t_patterns, auto t_seq_size) {
  std::size_t total_occs = 0;

  for (auto _ : t_state) {
    total_occs = 0;
    for (const auto &pattern: t_patterns) {
      auto m = pattern.size();
      unsigned char *pat = new unsigned char[m + 1];
      strncpy((char *) pat, pattern.c_str(), m);
      pat[m] = '\0';

      uint n_occs = 0;
      auto occs = t_idx.second->locate(pat, m, &n_occs);

      if (occs != nullptr) {
        total_occs += occs->size();
        delete occs;
      }
      delete[] pat;
    }
  }

  SetupDefaultCounters(t_state);
  t_state.counters["Collection_Size(bytes)"] = t_seq_size;
  t_state.counters["Size(bytes)"] = t_idx.second->size();
  t_state.counters["Bits_x_Symbol"] = t_idx.second->size() * 8.0 / t_seq_size;
  t_state.counters["Patterns"] = t_patterns.size();
  t_state.counters["Time_x_Pattern"] = benchmark::Counter(
      t_patterns.size(), benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
  t_state.counters["Occurrences"] = total_occs;
  t_state.counters["Time_x_Occurrence"] = benchmark::Counter(
      total_occs, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
};

auto BM_PrintQueryLocate = [](
    benchmark::State &t_state, const auto &t_idx_name, const auto &t_idx, const auto &t_patterns, auto t_seq_size) {
  std::string idx_name = t_idx_name;
  replace(idx_name.begin(), idx_name.end(), '/', '_');
  std::string output_filename = "result-" + idx_name + ".txt";

  std::size_t total_occs = 0;

  for (auto _ : t_state) {
    std::ofstream out(output_filename);
    total_occs = 0;
    for (const auto &pattern: t_patterns) {
      auto m = pattern.size();
      unsigned char *pat = new unsigned char[m + 1];
      strncpy((char *) pat, pattern.c_str(), m);
      pat[m] = '\0';

      out << pat << std::endl;
      uint n_occs = 0;
      auto occs = t_idx.second->locate(pat, m, &n_occs);

      if (occs != nullptr) {
        total_occs += occs->size();

        sort(occs->begin(), occs->end());
        for (const auto &item  : *occs) {
          out << "  " << item << std::endl;
        }
        delete occs;
      }
    }
  }

  SetupDefaultCounters(t_state);
  t_state.counters["Collection_Size(bytes)"] = t_seq_size;
  t_state.counters["Size(bytes)"] = t_idx.second->size();
  t_state.counters["Bits_x_Symbol"] = t_idx.second->size() * 8.0 / t_seq_size;
  t_state.counters["Patterns"] = t_patterns.size();
  t_state.counters["Time_x_Pattern"] = benchmark::Counter(
      t_patterns.size(), benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
  t_state.counters["Occurrences"] = total_occs;
  t_state.counters["Time_x_Occurrence"] = benchmark::Counter(
      total_occs, benchmark::Counter::kIsIterationInvariantRate | benchmark::Counter::kInvert);
};

long filesize(const std::string &t_filename);

int main(int argc, char **argv) {
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_patterns.empty() || FLAGS_data_name.empty() || FLAGS_data_dir.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  // Query patterns
  std::vector<std::string> patterns;
  {
    std::ifstream pattern_file(FLAGS_patterns.c_str(), std::ios_base::binary);
    if (!pattern_file) {
      std::cerr << "ERROR: Failed to open patterns file!" << std::endl;
      return 3;
    }

    std::string buf;
    while (std::getline(pattern_file, buf)) {
      if (buf.empty())
        continue;

      patterns.emplace_back(buf);
    }
    pattern_file.close();
  }

  // Indexes
  std::string lz_idx_fn = "lzi_" + FLAGS_data_name;
  std::string lze_idx_fn = "lzei_" + FLAGS_data_name;

  std::string lzi_path = FLAGS_data_dir + "/" + lz_idx_fn;
  std::string lzei_path = FLAGS_data_dir + "/" + lze_idx_fn;

  FILE *lzi_fd = fopen((FLAGS_data_dir + "/" + lz_idx_fn).c_str(), "r");
  FILE *lzei_fd = fopen((FLAGS_data_dir + "/" + lze_idx_fn).c_str(), "r");

  std::vector<std::pair<const char *, std::shared_ptr<lz77index::static_selfindex>>> indexes = {
      {"lz-index", std::shared_ptr<lz77index::static_selfindex>(lz77index::static_selfindex_lz77::load(lzi_fd))},
      {"lze-index", std::shared_ptr<lz77index::static_selfindex>(lz77index::static_selfindex_lzend::load(lzei_fd))},
  };

  auto coll_size = filesize(FLAGS_data_dir + "/" + FLAGS_data_name);

  std::string print_bm_prefix = "Print-";
  for (const auto &index: indexes) {
    benchmark::RegisterBenchmark(index.first, BM_QueryLocate, index, patterns, coll_size);

    if (FLAGS_print_result) {
      auto print_bm_name = print_bm_prefix + index.first;
      benchmark::RegisterBenchmark(print_bm_name.c_str(), BM_PrintQueryLocate, index.first, index, patterns, coll_size);
    }
  }

  benchmark::Initialize(&argc, argv);
  benchmark::RunSpecifiedBenchmarks();

  return 0;
}

long filesize(const std::string &t_filename) {
  struct stat stat_buf;
  int rc = stat(t_filename.c_str(), &stat_buf);
  return rc == 0 ? stat_buf.st_size : -1;
}
