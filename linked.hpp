#pragma once
#include "allocator.hpp"

class LinkedAllocator : public Allocator {
public:
    using Allocator::Allocator;

    const char* name() const override { return "enlazada"; }
    std::size_t payloadBytes() const override { return disk_.blockSizeBytes() - POINTER_BYTES; }

    CreateStatus create(FileEntry& file) override;
    void remove(const FileEntry& file) override;
    AccessResult access(const FileEntry& file, std::size_t logicalBlock) const override;
};
