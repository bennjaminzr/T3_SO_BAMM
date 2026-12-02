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
