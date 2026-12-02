#include "linked.hpp"

CreateStatus LinkedAllocator::create(FileEntry& file) {
    const std::size_t payload = payloadBytes();
    const std::size_t count = (file.sizeBytes + payload - 1) / payload;
    if (disk_.freeBlocks() < count) return CreateStatus::NoSpace;

    const std::vector<std::size_t> chosen = disk_.findFreeBlocks(count);
    file.overheadBytes = count * POINTER_BYTES;
    file.indexBlocks.clear();
    file.blocks = chosen;
    for (std::size_t block : chosen) disk_.occupy(block, file.id, BlockKind::Data);
    for (std::size_t i = 0; i + 1 < chosen.size(); ++i) {
        disk_.setNext(chosen[i], static_cast<long>(chosen[i + 1]));
    }
    return CreateStatus::Ok;
}

void LinkedAllocator::remove(const FileEntry& file) {
    for (std::size_t block : file.blocks) disk_.release(block);
}

AccessResult LinkedAllocator::access(const FileEntry& file, std::size_t logicalBlock) const {
    AccessResult result;
    if (logicalBlock >= file.blocks.size()) return result;

    std::size_t current = file.blocks.front();
    std::size_t accesses = 1;
    for (std::size_t i = 0; i < logicalBlock; ++i) {
        const long next = disk_.nextOf(current);
        if (next == Disk::NONE) return result;
        current = static_cast<std::size_t>(next);
        ++accesses;
    }
    result.ok = true;
    result.physicalBlock = current;
    result.diskAccesses = accesses;
    return result;
}
