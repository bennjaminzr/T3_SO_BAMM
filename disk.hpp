#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

enum class BlockKind : std::uint8_t { Free, Data, Index };

class Disk {
public:
    static constexpr long NONE = -1;
    static constexpr int NO_OWNER = -1;

    Disk(std::size_t diskMB, std::size_t blockKB);

    std::size_t totalBlocks() const { return owner_.size(); }
    std::size_t blockSizeBytes() const { return blockBytes_; }
    std::size_t freeBlocks() const { return freeCount_; }
    std::size_t usedBlocks() const { return totalBlocks() - freeCount_; }

    bool isFree(std::size_t block) const { return kind_[block] == BlockKind::Free; }
    int ownerOf(std::size_t block) const { return owner_[block]; }
    BlockKind kindOf(std::size_t block) const { return kind_[block]; }
    long nextOf(std::size_t block) const { return next_[block]; }

    void occupy(std::size_t block, int fileId, BlockKind kind);
    void release(std::size_t block);
    void setNext(std::size_t block, long next);

    long findFirstFit(std::size_t count) const;
    std::vector<std::size_t> findFreeBlocks(std::size_t count) const;

    std::size_t largestFreeRun() const;
    std::size_t freeRunCount() const;
    double externalFragmentation() const;

private:
    std::size_t blockBytes_;
    std::size_t freeCount_;
    std::vector<int> owner_;
    std::vector<BlockKind> kind_;
    std::vector<long> next_;
};
