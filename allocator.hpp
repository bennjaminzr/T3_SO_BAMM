#pragma once
#include <cstddef>
#include <vector>

struct FileEntry {
    int id = 0;
    std::size_t sizeBytes = 0;
    std::size_t overheadBytes = 0;
    std::vector<std::size_t> blocks;
    std::vector<std::size_t> indexBlocks;
};
