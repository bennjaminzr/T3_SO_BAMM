#include "contiguous.hpp"

CreateStatus ContiguousAllocator::create(FileEntry& file) {
    const std::size_t blockBytes = disk_.blockSizeBytes();
    const std::size_t count = (file.sizeBytes + blockBytes - 1) / blockBytes;
    if (disk_.freeBlocks() < count) return CreateStatus::NoSpace;

    const long start = disk_.findFirstFit(count);
    if (start < 0) return CreateStatus::Fragmented;

    file.overheadBytes = 0;
    file.blocks.clear();
    file.indexBlocks.clear();
    for (std::size_t i = 0; i < count; ++i) {
        const std::size_t block = static_cast<std::size_t>(start) + i;
        disk_.occupy(block, file.id, BlockKind::Data);
        file.blocks.push_back(block);
    }
    return CreateStatus::Ok;
}

void ContiguousAllocator::remove(const FileEntry& file) {
    for (std::size_t block : file.blocks) disk_.release(block);
}

AccessResult ContiguousAllocator::access(const FileEntry& file, std::size_t logicalBlock) const {
    AccessResult result;
    if (logicalBlock >= file.blocks.size()) return result;
    result.ok = true;
    result.physicalBlock = file.blocks.front() + logicalBlock;
    result.diskAccesses = 1;
    return result;
}
