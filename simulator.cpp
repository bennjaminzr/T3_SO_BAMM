#include "simulator.hpp"

#include <iomanip>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "contiguous.hpp"
#include "indexed.hpp"
#include "linked.hpp"

namespace {

const double CREATE_PERIOD_SECONDS = 2.0;
const double MAINTENANCE_START_SECONDS = 30.0;
const double MAINTENANCE_PERIOD_SECONDS = 5.0;
const std::size_t MAX_BLOCKS_SHOWN = 8;

std::unique_ptr<Allocator> makeAllocator(Mechanism mechanism, Disk& disk) {
    switch (mechanism) {
        case Mechanism::Contiguous: return std::make_unique<ContiguousAllocator>(disk);
        case Mechanism::Linked: return std::make_unique<LinkedAllocator>(disk);
        case Mechanism::Indexed: return std::make_unique<IndexedAllocator>(disk);
    }
    return nullptr;
}

std::mt19937 makeGenerator(unsigned seed) {
    return std::mt19937(seed != 0 ? seed : std::random_device{}());
}

std::string blockList(const std::vector<std::size_t>& blocks) {
    std::ostringstream out;
    out << "[";
    const std::size_t shown = blocks.size() < MAX_BLOCKS_SHOWN ? blocks.size() : MAX_BLOCKS_SHOWN;
    for (std::size_t i = 0; i < shown; ++i) {
        if (i > 0) out << " ";
        out << blocks[i];
    }
    if (blocks.size() > shown) out << " ...";
    out << "]";
    return out.str();
}

std::string describeBlocks(const FileEntry& file) {
    std::string text = std::to_string(file.blocks.size()) + " bloques " + blockList(file.blocks);
    if (!file.indexBlocks.empty()) {
        text += " (+ " + std::to_string(file.indexBlocks.size()) + " de índice " +
                blockList(file.indexBlocks) + ")";
    }
    return text;
}

std::string timeLabel(double seconds) {
    return "[t=" + std::to_string(static_cast<long>(seconds)) + "s]";
}

}

Simulator::Simulator(const Params& params)
    : params_(params),
      disk_(params.diskMB, params.blockKB),
      allocator_(makeAllocator(params.mechanism, disk_)),
      rng_(makeGenerator(params.seed)) {}

void Simulator::printHeader() const {
    std::cout << "\nDisco: " << params_.diskMB << " MB, bloque: " << params_.blockKB << " KB ("
              << disk_.totalBlocks() << " bloques)\n"
              << "Mecanismo: " << mechanismName(params_.mechanism) << "\n"
              << "Archivos: " << params_.minFileKB << " a " << params_.maxFileKB << " KB\n"
              << "Velocidad de simulación: x" << params_.speed << "\n\n";
}

void Simulator::periodicLoop(double firstTickSeconds, double periodSeconds,
                             const std::function<void(double)>& action) {
    std::unique_lock<std::mutex> lock(mutex_);
    for (std::size_t tickNumber = 0;; ++tickNumber) {
        const double tick = firstTickSeconds + static_cast<double>(tickNumber) * periodSeconds;
        const auto deadline =
            start_ + std::chrono::duration_cast<Clock::duration>(
                         std::chrono::duration<double>(tick / params_.speed));
        if (wake_.wait_until(lock, deadline, [this] { return finished_; })) return;
        action(tick);
    }
}

std::map<int, FileEntry>::iterator Simulator::pickRandomFile() {
    std::uniform_int_distribution<std::size_t> pickIndex(0, files_.size() - 1);
    return std::next(files_.begin(), static_cast<std::ptrdiff_t>(pickIndex(rng_)));
}

std::string Simulator::recordFragmentation(double tickSeconds) {
    FragmentationSample sample;
    sample.timeSeconds = tickSeconds;
    sample.fragmentation = disk_.externalFragmentation();
    sample.freeRuns = disk_.freeRunCount();
    sample.largestRun = disk_.largestFreeRun();
    sample.freeBlocks = disk_.freeBlocks();
    fragmentationSamples_.push_back(sample);

    std::ostringstream out;
    out << "       fragmentación externa: " << std::fixed << std::setprecision(1)
        << sample.fragmentation * 100.0 << "% | " << sample.freeRuns
        << (sample.freeRuns == 1 ? " hueco" : " huecos") << " | mayor hueco: " << sample.largestRun
        << " bloques | libres: " << sample.freeBlocks << "\n";
    return out.str();
}

SimulationStats Simulator::collectStats() const {
    SimulationStats stats;
    stats.mechanism = params_.mechanism;
    stats.endStatus = endStatus_;
    stats.durationSeconds = endSeconds_;
    stats.filesCreated = filesCreated_;
    stats.filesDeleted = filesDeleted_;
    stats.filesPresent = files_.size();
    stats.totalBlocks = disk_.totalBlocks();
    stats.usedBlocks = disk_.usedBlocks();
    stats.blockSizeBytes = disk_.blockSizeBytes();

    const std::size_t payload = allocator_->payloadBytes();
    for (const auto& entry : files_) {
        const FileEntry& file = entry.second;
        stats.usefulBytes += file.sizeBytes;
        stats.overheadBytes += file.overheadBytes;
        stats.internalFragmentationBytes += file.blocks.size() * payload - file.sizeBytes;
    }

    stats.finalExternalFragmentation = disk_.externalFragmentation();
    double sum = 0.0;
    for (const FragmentationSample& sample : fragmentationSamples_) {
        sum += sample.fragmentation;
        if (sample.fragmentation > stats.maxExternalFragmentation) {
            stats.maxExternalFragmentation = sample.fragmentation;
        }
    }
    if (!fragmentationSamples_.empty()) {
        stats.averageExternalFragmentation = sum / static_cast<double>(fragmentationSamples_.size());
    }

    stats.access = accessStats_;
    return stats;
}

void Simulator::createFile(double tickSeconds) {
    std::uniform_int_distribution<std::size_t> pickSizeKB(params_.minFileKB, params_.maxFileKB);
    const std::size_t sizeKB = pickSizeKB(rng_);

    FileEntry file;
    file.id = nextFileId_;
    file.sizeBytes = sizeKB * 1024;

    const CreateStatus status = allocator_->create(file);
    if (status != CreateStatus::Ok) {
        std::cout << timeLabel(tickSeconds) << " NO SE PUEDE CREAR archivo " << file.id << " | "
                  << sizeKB << " KB | ";
        if (status == CreateStatus::NoSpace) {
            std::cout << "no hay espacio suficiente (bloques libres: " << disk_.freeBlocks() << ")\n";
        } else {
            const std::size_t payload = allocator_->payloadBytes();
            const std::size_t blocksNeeded = (file.sizeBytes + payload - 1) / payload;
            std::cout << "hay " << disk_.freeBlocks()
                      << " bloques libres pero ningún hueco contiguo alcanza (mayor hueco: "
                      << disk_.largestFreeRun() << " bloques, el archivo necesita " << blocksNeeded
                      << ")\n";
        }
        endStatus_ = status;
        endSeconds_ = tickSeconds;
        finished_ = true;
        wake_.notify_all();
        return;
    }

    ++nextFileId_;
    ++filesCreated_;
    std::cout << timeLabel(tickSeconds) << " CREA archivo " << file.id << " | " << sizeKB << " KB | "
              << describeBlocks(file) << "\n"
              << recordFragmentation(tickSeconds);
    files_.emplace(file.id, std::move(file));
}

void Simulator::deleteRandomFile(double tickSeconds) {
    if (files_.empty()) return;

    const auto victim = pickRandomFile();
    const FileEntry& file = victim->second;
    allocator_->remove(file);
    std::cout << timeLabel(tickSeconds) << " ELIMINA archivo " << file.id << " | "
              << file.sizeBytes / 1024 << " KB | libera " << describeBlocks(file) << "\n";
    files_.erase(victim);
    ++filesDeleted_;
    std::cout << recordFragmentation(tickSeconds);
}

void Simulator::accessRandomFile(double tickSeconds) {
    if (files_.empty()) return;

    const FileEntry& file = pickRandomFile()->second;
    std::uniform_int_distribution<std::size_t> pickPosition(0, file.sizeBytes - 1);
    const std::size_t position = pickPosition(rng_);
    const std::size_t logicalBlock = position / allocator_->payloadBytes();

    const AccessResult result = allocator_->access(file, logicalBlock);
    std::cout << timeLabel(tickSeconds) << " ACCESO archivo " << file.id << " | posición "
              << position << " B | bloque lógico " << logicalBlock;
    if (!result.ok) {
        std::cout << " | no se pudo localizar el bloque\n";
        return;
    }
    accessStats_.record(result.diskAccesses);
    std::cout << " | bloque físico " << result.physicalBlock << " | " << result.diskAccesses
              << (result.diskAccesses == 1 ? " acceso" : " accesos") << " a disco\n";
}

void Simulator::run() {
    std::cout << std::unitbuf;
    printHeader();
    start_ = Clock::now();

    std::thread creator([this] {
        periodicLoop(CREATE_PERIOD_SECONDS, CREATE_PERIOD_SECONDS,
                     [this](double tick) { createFile(tick); });
    });
    std::thread deleter([this] {
        periodicLoop(MAINTENANCE_START_SECONDS, MAINTENANCE_PERIOD_SECONDS,
                     [this](double tick) { deleteRandomFile(tick); });
    });
    std::thread reader([this] {
        periodicLoop(MAINTENANCE_START_SECONDS, MAINTENANCE_PERIOD_SECONDS,
                     [this](double tick) { accessRandomFile(tick); });
    });
    creator.join();
    deleter.join();
    reader.join();

    std::cout << "\nSimulación terminada.\n";
    printStats(collectStats(), std::cout);
}
