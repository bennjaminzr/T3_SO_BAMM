#pragma once
#include "allocator.hpp"

class IndexedAllocator : public Allocator {
public:
    using Allocator::Allocator;

    const char* name() const override { return "indexada"; }
    std::size_t payloadBytes() const override { return disk_.blockSizeBytes(); }

    CreateStatus create(FileEntry& file) override;
    void remove(const FileEntry& file) override;
    AccessResult access(const FileEntry& file, std::size_t logicalBlock) const override;

private:
    std::size_t pointersPerIndexBlock() const;
};
