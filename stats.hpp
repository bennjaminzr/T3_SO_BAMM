#pragma once
#include <cstddef>
#include <iosfwd>

#include "allocator.hpp"
#include "params.hpp"

struct AccessStats {
    std::size_t count = 0;
    std::size_t totalDiskAccesses = 0;
    std::size_t maxDiskAccesses = 0;

    void record(std::size_t diskAccesses);
    double average() const;
};

struct SimulationStats {
    Mechanism mechanism = Mechanism::Contiguous;
    CreateStatus endStatus = CreateStatus::Ok;
    double durationSeconds = 0.0;

    std::size_t filesCreated = 0;
    std::size_t filesDeleted = 0;
    std::size_t filesPresent = 0;

    std::size_t totalBlocks = 0;
    std::size_t usedBlocks = 0;
    std::size_t blockSizeBytes = 0;

    std::size_t usefulBytes = 0;
    std::size_t overheadBytes = 0;
    std::size_t internalFragmentationBytes = 0;

    double finalExternalFragmentation = 0.0;
    double averageExternalFragmentation = 0.0;
    double maxExternalFragmentation = 0.0;

    AccessStats access;
};

void printStats(const SimulationStats& stats, std::ostream& out);
