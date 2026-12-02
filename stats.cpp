#include "stats.hpp"

#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>

namespace {

std::string percentLabel(double fraction) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(1) << fraction * 100.0 << "%";
    return out.str();
}

std::string bytesLabel(std::size_t bytes) {
    std::ostringstream out;
    out << bytes << " B (" << std::fixed << std::setprecision(1)
        << static_cast<double>(bytes) / 1024.0 << " KB)";
    return out.str();
}

const char* endReasonLabel(CreateStatus status) {
    switch (status) {
        case CreateStatus::NoSpace:
            return "no hay espacio suficiente para el siguiente archivo";
        case CreateStatus::Fragmented:
            return "fragmentación externa (hay bloques libres pero ningún hueco contiguo alcanza)";
        case CreateStatus::Ok:
            break;
    }
    return "ninguno";
}

}

void AccessStats::record(std::size_t diskAccesses) {
    ++count;
    totalDiskAccesses += diskAccesses;
    if (diskAccesses > maxDiskAccesses) maxDiskAccesses = diskAccesses;
}

double AccessStats::average() const {
    if (count == 0) return 0.0;
    return static_cast<double>(totalDiskAccesses) / static_cast<double>(count);
}

void printStats(const SimulationStats& stats, std::ostream& out) {
    const double utilization =
        stats.totalBlocks == 0
            ? 0.0
            : static_cast<double>(stats.usedBlocks) / static_cast<double>(stats.totalBlocks);

    out << "\n===== Estadísticas finales =====\n"
        << "Mecanismo: " << mechanismName(stats.mechanism) << "\n"
        << "Motivo de término: " << endReasonLabel(stats.endStatus) << "\n"
        << "Duración simulada: " << static_cast<long>(stats.durationSeconds) << " s\n"
        << "Archivos: " << stats.filesCreated << " creados | " << stats.filesDeleted
        << " eliminados | " << stats.filesPresent << " presentes\n"
        << "Utilización del disco: " << stats.usedBlocks << " de " << stats.totalBlocks
        << " bloques (" << percentLabel(utilization) << ")\n"
        << "Datos útiles: " << bytesLabel(stats.usefulBytes) << "\n"
        << "Punteros/índices: " << bytesLabel(stats.overheadBytes) << "\n"
        << "Fragmentación interna: " << bytesLabel(stats.internalFragmentationBytes) << "\n"
        << "Fragmentación externa: final " << percentLabel(stats.finalExternalFragmentation)
        << " | promedio por evento " << percentLabel(stats.averageExternalFragmentation)
        << " | máxima " << percentLabel(stats.maxExternalFragmentation) << "\n"
        << "Accesos simulados: " << stats.access.count << "\n";

    if (stats.access.count == 0) {
        out << "Accesos a disco por localización: sin accesos\n";
        return;
    }
    out << "Accesos a disco por localización: promedio " << std::fixed << std::setprecision(2)
        << stats.access.average() << " | máximo " << stats.access.maxDiskAccesses << "\n";
}
