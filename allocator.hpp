#pragma once
#include <cstddef>
#include <vector>

#include "disk.hpp"

constexpr std::size_t POINTER_BYTES = 4;

struct FileEntry {
    int id = 0;
    std::size_t sizeBytes = 0;
    std::size_t overheadBytes = 0;
    std::vector<std::size_t> blocks;
    std::vector<std::size_t> indexBlocks;
};

enum class CreateStatus { Ok, NoSpace, Fragmented };

struct AccessResult {
    bool ok = false;
    std::size_t physicalBlock = 0;
    std::size_t diskAccesses = 0;
};

class Allocator {
public:
    explicit Allocator(Disk& disk) : disk_(disk) {}
    virtual ~Allocator() = default;

    virtual const char* name() const = 0;
    virtual std::size_t payloadBytes() const = 0;

    virtual CreateStatus create(FileEntry& file) = 0;
    virtual void remove(const FileEntry& file) = 0;
    virtual AccessResult access(const FileEntry& file, std::size_t logicalBlock) const = 0;

protected:
    Disk& disk_;
};
