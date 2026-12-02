#pragma once
#include <chrono>
#include <condition_variable>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <random>

#include "allocator.hpp"
#include "disk.hpp"
#include "params.hpp"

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
    void createFile(double tickSeconds);
    void deleteRandomFile(double tickSeconds);
    void accessRandomFile(double tickSeconds);

    Params params_;
    Disk disk_;
    std::unique_ptr<Allocator> allocator_;
    std::mt19937 rng_;
    std::map<int, FileEntry> files_;
    int nextFileId_ = 1;

    std::mutex mutex_;
    std::condition_variable wake_;
    bool finished_ = false;
    Clock::time_point start_;
};
