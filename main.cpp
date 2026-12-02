#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "allocator.hpp"
#include "contiguous.hpp"
#include "disk.hpp"
#include "indexed.hpp"
#include "linked.hpp"
#include "params.hpp"

namespace {

std::string blockList(const std::vector<std::size_t>& blocks) {
    const std::size_t maxShown = 8;
    std::ostringstream out;
    out << "[";
    const std::size_t shown = blocks.size() < maxShown ? blocks.size() : maxShown;
    for (std::size_t i = 0; i < shown; ++i) {
        if (i > 0) out << " ";
        out << blocks[i];
    }
    if (blocks.size() > shown) out << " ...";
    out << "]";
    return out.str();
}

}

int main(int argc, char** argv) {
    Params params;
    if (!readParams(argc, argv, params)) return 1;

    Disk disk(params.diskMB, params.blockKB);
    std::cout << "Disco: " << params.diskMB << " MB, bloque: " << params.blockKB << " KB ("
              << disk.totalBlocks() << " bloques)\n"
              << "Mecanismo: " << mechanismName(params.mechanism) << "\n"
              << "Archivos: " << params.minFileKB << " a " << params.maxFileKB << " KB\n";

    std::unique_ptr<Allocator> allocator;
    if (params.mechanism == Mechanism::Contiguous) {
        allocator = std::make_unique<ContiguousAllocator>(disk);
    } else if (params.mechanism == Mechanism::Linked) {
        allocator = std::make_unique<LinkedAllocator>(disk);
    } else {
        allocator = std::make_unique<IndexedAllocator>(disk);
    }

    const std::size_t sizesKB[] = {params.minFileKB, (params.minFileKB + params.maxFileKB) / 2,
                                   params.maxFileKB};
    std::vector<FileEntry> files;
    for (std::size_t i = 0; i < 3; ++i) {
        FileEntry file;
        file.id = static_cast<int>(i) + 1;
        file.sizeBytes = sizesKB[i] * 1024;
        const CreateStatus status = allocator->create(file);
        if (status != CreateStatus::Ok) {
            std::cout << "Archivo " << file.id << " (" << sizesKB[i] << " KB): no se pudo crear ("
                      << (status == CreateStatus::NoSpace ? "sin espacio" : "fragmentación externa")
                      << ")\n";
            break;
        }
        std::cout << "Archivo " << file.id << " (" << sizesKB[i] << " KB): " << file.blocks.size()
                  << " bloques " << blockList(file.blocks);
        if (!file.indexBlocks.empty()) {
            std::cout << " + " << file.indexBlocks.size() << " de índice "
                      << blockList(file.indexBlocks);
        }
        std::cout << "\n";
        files.push_back(file);
    }

    for (const FileEntry& file : files) {
        const std::size_t logicals[] = {0, file.blocks.size() - 1};
        for (std::size_t logical : logicals) {
            const AccessResult result = allocator->access(file, logical);
            std::cout << "Acceso archivo " << file.id << ", bloque lógico " << logical
                      << " -> bloque físico " << result.physicalBlock << ", "
                      << result.diskAccesses << " acceso(s)\n";
        }
    }
    std::cout << "Bloques usados: " << disk.usedBlocks() << " de " << disk.totalBlocks() << "\n";
    return 0;
}
