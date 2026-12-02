#include "disk.hpp"

Disk::Disk(std::size_t diskMB, std::size_t blockKB)
    : blockBytes_(blockKB * 1024),
      freeCount_((diskMB * 1024) / blockKB),
      owner_(freeCount_, NO_OWNER),
      kind_(freeCount_, BlockKind::Free),
      next_(freeCount_, NONE) {}

void Disk::occupy(std::size_t block, int fileId, BlockKind kind) {
    if (kind_[block] == BlockKind::Free) --freeCount_;
    owner_[block] = fileId;
    kind_[block] = kind;
    next_[block] = NONE;
}

void Disk::release(std::size_t block) {
    if (kind_[block] != BlockKind::Free) ++freeCount_;
    owner_[block] = NO_OWNER;
    kind_[block] = BlockKind::Free;
    next_[block] = NONE;
}

void Disk::setNext(std::size_t block, long next) {
    next_[block] = next;
}

long Disk::findFirstFit(std::size_t count) const {
    if (count == 0) return NONE;
    std::size_t run = 0;
    for (std::size_t i = 0; i < kind_.size(); ++i) {
        run = (kind_[i] == BlockKind::Free) ? run + 1 : 0;
        if (run == count) return static_cast<long>(i + 1 - count);
    }
    return NONE;
}

std::vector<std::size_t> Disk::findFreeBlocks(std::size_t count) const {
    std::vector<std::size_t> found;
    if (count > freeCount_) return found;
    found.reserve(count);
    for (std::size_t i = 0; i < kind_.size() && found.size() < count; ++i) {
        if (kind_[i] == BlockKind::Free) found.push_back(i);
    }
    return found;
}

std::size_t Disk::largestFreeRun() const {
    std::size_t run = 0;
    std::size_t largest = 0;
    for (BlockKind kind : kind_) {
        run = (kind == BlockKind::Free) ? run + 1 : 0;
        if (run > largest) largest = run;
    }
    return largest;
}

std::size_t Disk::freeRunCount() const {
    std::size_t runs = 0;
    bool insideFreeRun = false;
    for (BlockKind kind : kind_) {
        const bool isFreeBlock = (kind == BlockKind::Free);
        if (isFreeBlock && !insideFreeRun) ++runs;
        insideFreeRun = isFreeBlock;
    }
    return runs;
}

double Disk::externalFragmentation() const {
    if (freeCount_ == 0) return 0.0;
    return 1.0 - static_cast<double>(largestFreeRun()) / static_cast<double>(freeCount_);
}
