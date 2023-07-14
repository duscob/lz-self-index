//
// Created by Dustin Cobas <dustin.cobas@gmail.com> on 1/18/21.
//

#include <string>
#include <utility>
#include <vector>
#include <iostream>
#include <sys/stat.h>
#include <memory>

#include <gflags/gflags.h>

#include <benchmark/benchmark.h>

#include "bm_locate.h"
#include "../lzi_lib/src/static_selfindex.h"

DEFINE_string(patterns, "", "Patterns file. (MANDATORY)");
DEFINE_string(data_dir, "./", "Data directory.");
DEFINE_string(data_name, "data", "Data file basename.");

DEFINE_bool(report_stats, false, "Report statistics for benchmark (mean, median, ...).");
DEFINE_int32(reps, 5, "Repetitions for the locate query benchmark.");
DEFINE_double(min_time, 0, "Minimum time (seconds) for the locate query micro benchmark.");

DEFINE_bool(print_result, false, "Execute benchmark that print results per index.");

long filesize(const std::string &t_filename);

class Factory {
 public:
  enum class IndexEnum {
    LZ_INDEX = 0,
    LZE_INDEX,
  };

  Factory(std::string t_data_dir, std::string t_data_name)
      : data_dir_{std::move(t_data_dir)}, data_name_{std::move(t_data_name)} {
    n_ = filesize(data_dir_ + "/" + data_name_);
  }

  auto sizeSequence() const { return n_; }

  struct Index {
    std::shared_ptr<lz77index::static_selfindex> idx;
    std::size_t size = 0;
  };

  Index make(IndexEnum t_index_type) {
    auto it = indexes_.find(t_index_type);
    if (it != indexes_.end()) {
      return it->second;
    }

    Index index;
    switch (t_index_type) {
      case IndexEnum::LZ_INDEX : {
        std::string lz_idx_fn = "lzi_" + data_name_;
        std::string lzi_path = data_dir_ + "/" + lz_idx_fn;
        FILE *lzi_fd = fopen((data_dir_ + "/" + lz_idx_fn).c_str(), "r");

        index.idx.reset(lz77index::static_selfindex_lz77::load(lzi_fd));
        index.size = index.idx->size();

        fclose(lzi_fd);
        break;
      }

      case IndexEnum::LZE_INDEX : {
        std::string lze_idx_fn = "lzei_" + data_name_;
        std::string lzei_path = data_dir_ + "/" + lze_idx_fn;
        FILE *lzei_fd = fopen((data_dir_ + "/" + lze_idx_fn).c_str(), "r");

        index.idx.reset(lz77index::static_selfindex_lzend::load(lzei_fd));
        index.size = index.idx->size();

        fclose(lzei_fd);
        break;
      }
    }

    if (index.idx) {
      indexes_[t_index_type] = index;
    }

    return index;
  }

 private:
  std::string data_dir_;
  std::string data_name_;

  std::size_t n_ = 0;

  std::map<IndexEnum, Index> indexes_;
};


int main(int argc, char **argv) {
  gflags::AllowCommandLineReparsing();
  gflags::ParseCommandLineFlags(&argc, &argv, false);

  if (FLAGS_patterns.empty() || FLAGS_data_name.empty() || FLAGS_data_dir.empty()) {
    std::cerr << "Command-line error!!!" << std::endl;
    return 1;
  }

  // Query patterns
  auto patterns = ReadPatterns(FLAGS_patterns);

  // Indexes
  auto factory = std::make_shared<Factory>(FLAGS_data_dir, FLAGS_data_name);
  auto n = factory->sizeSequence();

  struct IndexConfig {
    std::string name;
    Factory::IndexEnum type;
  };

  std::vector<IndexConfig> idx_configs = {
      {"LZ-Index", Factory::IndexEnum::LZ_INDEX},
      {"LZE-Index", Factory::IndexEnum::LZE_INDEX},
  };

  LocateBenchmarkConfig locate_bm_config{FLAGS_report_stats, FLAGS_reps, FLAGS_min_time, FLAGS_print_result};

  for (const auto &idx_config : idx_configs) {
    // Index builder
    auto make_index = [factory, idx_config](const auto &tt_state) {
      auto idx = factory->make(idx_config.type);

      auto locate = [idx](auto ttt_pattern) {
        uint n_occs = 0;
        auto occs_ptr = idx.idx->locate((unsigned char *) ttt_pattern.c_str(), ttt_pattern.size(), &n_occs);
        auto occs = std::move(*occs_ptr);

        delete occs_ptr;
        return occs;
      };

      return std::make_pair(locate, idx.size);
    };

    // Benchmarks
    auto bms = RegisterLocateBenchmarks(idx_config.name, make_index, patterns, n, locate_bm_config, false);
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
