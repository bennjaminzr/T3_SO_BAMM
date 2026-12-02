#pragma once
#include <chrono>
#include <condition_variable>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <random>
#include <string>
#include <vector>

#include "allocator.hpp"
#include "disk.hpp"
#include "params.hpp"
#include "stats.hpp"

struct FragmentationSample {
    double timeSeconds = 0.0;
    double fragmentation = 0.0;
    std::size_t freeRuns = 0;
    std::size_t largestRun = 0;
    std::size_t freeBlocks = 0;
};

class Simulator {
public:
    explicit Simulator(const Params& params);

    void run();

private:
    using Clock = std::chrono::steady_clock;

    void printHeader() const;
    void periodicLoop(double firstTickSeconds, double periodSeconds,
                      const std::function<void(double)>& action);
    std::map<int, FileEntry>::iterator pickRandomFile();
    std::string recordFragmentation(double tickSeconds);
    SimulationStats collectStats() const;
    void createFile(double tickSeconds);
    void deleteRandomFile(double tickSeconds);
    void accessRandomFile(double tickSeconds);

    Params params_;
    Disk disk_;
    std::unique_ptr<Allocator> allocator_;
    std::mt19937 rng_;
    std::map<int, FileEntry> files_;
    int nextFileId_ = 1;
    std::vector<FragmentationSample> fragmentationSamples_;
    std::size_t filesCreated_ = 0;
    std::size_t filesDeleted_ = 0;
    AccessStats accessStats_;
    CreateStatus endStatus_ = CreateStatus::Ok;
    double endSeconds_ = 0.0;

    std::mutex mutex_;
    std::condition_variable wake_;
    bool finished_ = false;
    Clock::time_point start_;
};
