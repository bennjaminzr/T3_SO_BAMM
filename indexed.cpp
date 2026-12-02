#include "indexed.hpp"

std::size_t IndexedAllocator::pointersPerIndexBlock() const {
    return disk_.blockSizeBytes() / POINTER_BYTES - 1;
}

CreateStatus IndexedAllocator::create(FileEntry& file) {
    const std::size_t blockBytes = disk_.blockSizeBytes();
    const std::size_t dataCount = (file.sizeBytes + blockBytes - 1) / blockBytes;
    const std::size_t perIndex = pointersPerIndexBlock();
    const std::size_t indexCount = (dataCount + perIndex - 1) / perIndex;
    if (disk_.freeBlocks() < dataCount + indexCount) return CreateStatus::NoSpace;

    const std::vector<std::size_t> chosen = disk_.findFreeBlocks(dataCount + indexCount);
    file.overheadBytes = indexCount * blockBytes;
    file.indexBlocks.assign(chosen.begin(), chosen.begin() + static_cast<long>(indexCount));
    file.blocks.assign(chosen.begin() + static_cast<long>(indexCount), chosen.end());

    for (std::size_t block : file.indexBlocks) disk_.occupy(block, file.id, BlockKind::Index);
    for (std::size_t block : file.blocks) disk_.occupy(block, file.id, BlockKind::Data);
    for (std::size_t i = 0; i + 1 < file.indexBlocks.size(); ++i) {
        disk_.setNext(file.indexBlocks[i], static_cast<long>(file.indexBlocks[i + 1]));
    }
    return CreateStatus::Ok;
}

void IndexedAllocator::remove(const FileEntry& file) {
    for (std::size_t block : file.indexBlocks) disk_.release(block);
    for (std::size_t block : file.blocks) disk_.release(block);
}

AccessResult IndexedAllocator::access(const FileEntry& file, std::size_t logicalBlock) const {
    AccessResult result;
    if (logicalBlock >= file.blocks.size() || file.indexBlocks.empty()) return result;

    const std::size_t hops = logicalBlock / pointersPerIndexBlock();
    std::size_t current = file.indexBlocks.front();
    std::size_t accesses = 1;
    for (std::size_t i = 0; i < hops; ++i) {
        const long next = disk_.nextOf(current);
        if (next == Disk::NONE) return result;
        current = static_cast<std::size_t>(next);
        ++accesses;
    }
    result.ok = true;
    result.physicalBlock = file.blocks[logicalBlock];
    result.diskAccesses = accesses + 1;
    return result;
}
