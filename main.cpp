#include <iostream>
#include <vector>

#include "allocator.hpp"
#include "contiguous.hpp"
#include "disk.hpp"
#include "params.hpp"

int main(int argc, char** argv) {
    Params params;
    if (!readParams(argc, argv, params)) return 1;

    Disk disk(params.diskMB, params.blockKB);
    std::cout << "Disco: " << params.diskMB << " MB, bloque: " << params.blockKB << " KB ("
              << disk.totalBlocks() << " bloques)\n"
              << "Mecanismo: " << mechanismName(params.mechanism) << "\n"
              << "Archivos: " << params.minFileKB << " a " << params.maxFileKB << " KB\n";

    if (params.mechanism != Mechanism::Contiguous) {
        std::cout << "Este mecanismo todavía no está implementado.\n";
        return 0;
    }

    ContiguousAllocator allocator(disk);
    const std::size_t sizesKB[] = {params.minFileKB, (params.minFileKB + params.maxFileKB) / 2,
                                   params.maxFileKB};
    std::vector<FileEntry> files;
    for (std::size_t i = 0; i < 3; ++i) {
        FileEntry file;
        file.id = static_cast<int>(i) + 1;
        file.sizeBytes = sizesKB[i] * 1024;
        const CreateStatus status = allocator.create(file);
        if (status != CreateStatus::Ok) {
            std::cout << "Archivo " << file.id << " (" << sizesKB[i] << " KB): no se pudo crear ("
                      << (status == CreateStatus::NoSpace ? "sin espacio" : "fragmentación externa")
                      << ")\n";
            break;
        }
        std::cout << "Archivo " << file.id << " (" << sizesKB[i] << " KB): " << file.blocks.size()
                  << " bloques, del " << file.blocks.front() << " al " << file.blocks.back() << "\n";
        files.push_back(file);
    }

    for (const FileEntry& file : files) {
        const std::size_t lastLogical = file.blocks.size() - 1;
        const AccessResult result = allocator.access(file, lastLogical);
        std::cout << "Acceso archivo " << file.id << ", bloque lógico " << lastLogical
                  << " -> bloque físico " << result.physicalBlock << ", " << result.diskAccesses
                  << " acceso(s)\n";
    }
    std::cout << "Bloques usados: " << disk.usedBlocks() << " de " << disk.totalBlocks() << "\n";
    return 0;
}
