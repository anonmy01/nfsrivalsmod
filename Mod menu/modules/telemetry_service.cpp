#include "telemetry_service.h"
#include "../core/telemetry_catalog.h"
#include "../core/telemetry_identity.h"
#include "../core/telemetry_memory.h"
#include "../core/telemetry_resolver.h"
#include "../core/log.h"

#include <windows.h>
#include <atomic>
#include <algorithm>
#include <chrono>
#include <deque>
#include <mutex>
#include <sstream>

namespace nfsmod::telemetry {
namespace {

enum class CommandType { Reload, Copy, Export, Money };
struct Command {
    CommandType type;
    std::shared_ptr<const Snapshot> snapshot;
    WriteRequest write;
};

struct State {
    HANDLE stop = nullptr;
    HANDLE wake = nullptr;
    std::atomic<bool> demanded{false};
    std::atomic<ULONGLONG> heartbeat{0};
    std::atomic<bool> stopping{false};
    std::atomic<bool> started{false};
    std::mutex snapshotMutex;
    std::shared_ptr<const Snapshot> snapshot;
    std::mutex commandMutex;
    std::deque<Command> commands;
};

// Intentional process lifetime: DLL is pinned before hooks become active. No
// global std::thread/mutex destruction or join can occur under loader lock.
std::atomic<State*> g_state{nullptr};

State& Shared() {
    State* state = g_state.load(std::memory_order_acquire);
    if (state) return *state;
    State* candidate = new State;
    if (!g_state.compare_exchange_strong(state, candidate,
            std::memory_order_release, std::memory_order_acquire)) {
        delete candidate;
    } else {
        state = candidate;
    }
    return *state;
}

State* Existing() { return g_state.load(std::memory_order_acquire); }

std::wstring CatalogPath() {
    wchar_t path[32768]{};
    const DWORD n = GetModuleFileNameW(nullptr, path, 32768);
    if (!n || n >= 32768) return {};
    std::wstring directory(path);
    directory.resize(directory.find_last_of(L"\\/") + 1);
    return directory + L"Mod menu\\offsets\\telemetry_catalog.ini";
}

bool DemandActive() {
    auto& state = Shared();
    return state.demanded.load() && GetTickCount64() - state.heartbeat.load() <= 1500;
}

void Publish(std::shared_ptr<const Snapshot> snapshot) {
    auto& state = Shared();
    std::lock_guard<std::mutex> lock(state.snapshotMutex);
    state.snapshot.swap(snapshot);
}

bool Queue(Command command) {
    auto& state = Shared();
    if (!state.started || state.stopping || !DemandActive()) return false;
    std::unique_lock<std::mutex> lock(state.commandMutex, std::try_to_lock);
    if (!lock || state.commands.size() >= 8) return false;
    state.commands.push_back(std::move(command));
    lock.unlock();
    SetEvent(state.wake);
    return true;
}

bool Pop(Command& command) {
    auto& state = Shared();
    std::lock_guard<std::mutex> lock(state.commandMutex);
    if (state.commands.empty()) return false;
    command = std::move(state.commands.front());
    state.commands.pop_front();
    return true;
}

void Sample(Snapshot& snapshot) {
    const auto begin = std::chrono::steady_clock::now();
    snapshot.readings.clear();
    snapshot.stats = {};
    ++snapshot.sequence;
    snapshot.sampledAtMs = GetTickCount64();
    if (snapshot.catalog && snapshot.catalog->valid && snapshot.identity.valid) {
        Resolver resolver(&ReadLocalMemory, nullptr);
        snapshot.readings.reserve(snapshot.catalog->fields.size());
        for (const auto& field : snapshot.catalog->fields)
            snapshot.readings.push_back(resolver.Resolve(snapshot.identity.moduleBase,
                snapshot.identity.imageSize, field));
        snapshot.stats = resolver.Stats();
        snapshot.status = "Amostra concluida; leitura somente enquanto painel aberto";
    } else {
        if (snapshot.catalog) snapshot.readings.resize(snapshot.catalog->fields.size());
        for (auto& reading : snapshot.readings)
            reading.error = snapshot.identity.error.empty() ? "Catalogo invalido: offsets bloqueados" : snapshot.identity.error;
        snapshot.status = "Identidade/catalogo invalido; offsets bloqueados";
    }
    snapshot.sampleDurationMs = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - begin).count();
}

std::string WriteOne(const WriteRequest& request, const Snapshot& snapshot) {
    if (!DemandActive()) return "Escrita recusada: painel fechado/sem heartbeat";
    if (!snapshot.catalog || !snapshot.catalog->valid || !snapshot.identity.valid)
        return "Escrita recusada: identidade/catalogo invalido";
    const auto now = GetTickCount64();
    const auto maxAge = (std::max)(1000u, snapshot.catalog->intervalMs * 3);
    if (request.catalogRevision != snapshot.catalogRevision || request.snapshotSequence > snapshot.sequence ||
        !request.snapshotSequence || request.sampledAtMs > now || now - request.sampledAtMs > maxAge)
        return "Escrita recusada: amostra antiga ou catalogo recarregado";
    if (request.desiredValue < kMoneyMin || request.desiredValue > kMoneyMax ||
        request.expectedValue < kMoneyMin || request.expectedValue > kMoneyMax)
        return "Escrita recusada: faixa deve ser 0..2000000000";
    const Field* selected = nullptr;
    for (const auto& field : snapshot.catalog->fields) if (field.id == request.id) { selected = &field; break; }
    std::string reason;
    if (!selected || !CanWriteMoney(*selected, &reason)) return "Escrita recusada: " + reason;

    // A new resolver is essential: no pointer from a prior sample is reused.
    Resolver resolver(&ReadLocalMemory, nullptr);
    const Reading fresh = resolver.Resolve(snapshot.identity.moduleBase, snapshot.identity.imageSize, *selected);
    if (!fresh.address || !fresh.bits || *fresh.address != request.expectedAddress ||
        IntValue(fresh) != request.expectedValue)
        return "Escrita recusada: endereco/valor mudou; prepare novamente";
    if (*fresh.address >= snapshot.identity.moduleBase &&
        *fresh.address < snapshot.identity.moduleBase + snapshot.identity.imageSize)
        return "Escrita recusada: destino dentro da imagem PE";

    // Rewalk immediately before CAS; refuse a changed pointer chain/address.
    Resolver secondResolver(&ReadLocalMemory, nullptr);
    const Reading second = secondResolver.Resolve(snapshot.identity.moduleBase, snapshot.identity.imageSize, *selected);
    if (!second.address || !second.bits || second.address != fresh.address ||
        IntValue(second) != request.expectedValue || !DemandActive())
        return "Escrita recusada: cadeia/valor mudou durante validacao";
    std::int32_t observed = 0;
    if (!CompareExchangeMoney(*fresh.address, request.expectedValue, request.desiredValue, observed, reason))
        return "Escrita recusada: " + reason;
    std::int32_t after = 0;
    const bool read = ReadLocalMemory(nullptr, *fresh.address, &after, sizeof(after), reason);
    const std::string result = read && after == request.desiredValue
        ? "Escrito e verificado; a engine pode sobrescrever (sem persistencia)"
        : "Escrita ocorreu; releitura mudou/falhou (sem persistencia)";
    log::Info("[telemetry-write] id=%s address=%s expected=%d desired=%d verified=%s",
        request.id.c_str(), Hex(*fresh.address).c_str(), request.expectedValue,
        request.desiredValue, read && after == request.desiredValue ? "true" : "false");
    return result;
}

std::string Export(const Snapshot& snapshot) {
    if (!snapshot.catalog) return "Sem catalogo para exportar";
    const auto& catalogPath = snapshot.catalog->path;
    const auto offsets = catalogPath.find_last_of(L"\\/");
    const auto project = catalogPath.substr(0, offsets).find_last_of(L"\\/");
    if (project == std::wstring::npos) return "Caminho de exportacao invalido";
    const auto directory = catalogPath.substr(0, project + 1) + L"build\\B2V10";
    if (!CreateDirectoryW(directory.c_str(), nullptr) && GetLastError() != ERROR_ALREADY_EXISTS)
        return "Falha ao criar pasta de exportacao";
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t filename[160]{};
    swprintf_s(filename, L"\\snapshot_%04u%02u%02u_%02u%02u%02u_%03u_%llu.txt",
        now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond,
        now.wMilliseconds, static_cast<unsigned long long>(snapshot.sequence));
    const auto path = directory + filename;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_NEW, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return "Exportacao falhou (arquivo nao foi substituido)";
    const auto text = SerializeSnapshot(snapshot);
    DWORD count = 0;
    const bool ok = WriteFile(file, text.data(), static_cast<DWORD>(text.size()), &count, nullptr) && count == text.size();
    CloseHandle(file);
    return ok ? "Snapshot exportado: " + Utf8(path) : "Falha/parcial ao exportar snapshot";
}

DWORD WINAPI Worker(void*) {
    auto& state = Shared();
    IdentityCache identity;
    Snapshot current;
    current.workerRunning = true;
    bool initialized = false;
    bool wasDemanded = false;
    std::uint64_t nextSample = 0;
    HANDLE events[] = {state.stop, state.wake};
    try {
        Publish(std::make_shared<const Snapshot>(current));
        for (;;) {
            if (state.stopping || WaitForSingleObject(state.stop, 0) == WAIT_OBJECT_0) break;
            const bool demand = DemandActive();
            if (demand && !initialized) {
                current.catalog = std::make_shared<const Catalog>(LoadCatalog(CatalogPath()));
                ++current.catalogRevision;
                if (current.catalog->valid) current.identity = identity.Check(*current.catalog);
                initialized = true;
                nextSample = 0;
            }
            Command command{CommandType::Reload};
            while (Pop(command)) {
                if (state.stopping) break;
                ++current.actionSequence;
                current.clipboardText.reset();
                if (command.type == CommandType::Reload) {
                    current.catalog = std::make_shared<const Catalog>(LoadCatalog(CatalogPath()));
                    ++current.catalogRevision;
                    current.identity = current.catalog->valid ? identity.Check(*current.catalog) : Identity{};
                    current.actionMessage = current.catalog->valid ? "INI recarregado; confirmacoes de escrita expiraram"
                        : "INI invalido; offsets bloqueados";
                    initialized = true;
                    nextSample = 0;
                } else if (command.type == CommandType::Copy && command.snapshot) {
                    current.clipboardText = std::make_shared<const std::string>(SerializeSnapshot(*command.snapshot));
                    current.actionMessage = "Snapshot preparado para copiar";
                } else if (command.type == CommandType::Export && command.snapshot) {
                    current.actionMessage = Export(*command.snapshot);
                } else if (command.type == CommandType::Money) {
                    current.actionMessage = WriteOne(command.write, current);
                    log::Info("[telemetry-write] %s", current.actionMessage.c_str());
                    nextSample = 0;
                }
                Publish(std::make_shared<const Snapshot>(current));
            }
            if (demand && GetTickCount64() >= nextSample) {
                Sample(current);
                const auto interval = current.catalog ? current.catalog->intervalMs : 250;
                nextSample = GetTickCount64() + interval;
                Publish(std::make_shared<const Snapshot>(current));
            } else if (!demand && wasDemanded) {
                current.status = "Leitura pausada: painel fechado ou sem Present recente";
                Publish(std::make_shared<const Snapshot>(current));
            }
            wasDemanded = demand;
            const auto now = GetTickCount64();
            const DWORD wait = demand ? static_cast<DWORD>((std::min)(
                static_cast<std::uint64_t>(250), nextSample > now ? nextSample - now : 0)) : 250;
            if (WaitForMultipleObjects(2, events, FALSE, wait) == WAIT_OBJECT_0) break;
        }
    } catch (...) {
        current.status = "Worker interrompido por excecao C++; leitura desativada";
        log::Error("[telemetry] excecao no worker; leitura desativada");
    }
    state.stopping = true;
    current.workerRunning = false;
    current.status = "Worker encerrado; DLL permanece carregada enquanto houver hooks";
    try { Publish(std::make_shared<const Snapshot>(current)); } catch (...) {}
    return 0;
}

} // namespace

bool StartWorker() {
    auto& state = Shared();
    if (state.started.exchange(true)) return !state.stopping;
    state.stop = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    state.wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!state.stop || !state.wake) {
        state.stopping = true;
        if (state.stop) CloseHandle(state.stop);
        if (state.wake) CloseHandle(state.wake);
        state.stop = nullptr;
        state.wake = nullptr;
        return false;
    }
    HANDLE worker = CreateThread(nullptr, 0, Worker, nullptr, 0, nullptr);
    if (!worker) {
        state.stopping = true;
        CloseHandle(state.stop);
        CloseHandle(state.wake);
        state.stop = nullptr;
        state.wake = nullptr;
        return false;
    }
    CloseHandle(worker); // Thread runs independently; never joined in DllMain.
    return true;
}

void SetUiDemand(bool visible) {
    auto& state = Shared();
    if (visible) state.heartbeat = GetTickCount64();
    if (state.demanded.exchange(visible) != visible && state.wake) SetEvent(state.wake);
}

void RequestStop() {
    // DLL_PROCESS_DETACH must not allocate/construct synchronization objects.
    State* state = Existing();
    if (!state) return;
    state->stopping = true;
    state->demanded = false;
    if (state->stop) SetEvent(state->stop);
}

std::shared_ptr<const Snapshot> TrySnapshot() {
    auto& state = Shared();
    std::unique_lock<std::mutex> lock(state.snapshotMutex, std::try_to_lock);
    return lock ? state.snapshot : std::shared_ptr<const Snapshot>{};
}

bool RequestReload() { return Queue({CommandType::Reload}); }
bool RequestCopy(std::shared_ptr<const Snapshot> snapshot) { return Queue({CommandType::Copy, std::move(snapshot)}); }
bool RequestExport(std::shared_ptr<const Snapshot> snapshot) { return Queue({CommandType::Export, std::move(snapshot)}); }
bool RequestMoneyWrite(const WriteRequest& request) { return Queue({CommandType::Money, {}, request}); }

std::string SerializeSnapshot(const Snapshot& snapshot) {
    std::ostringstream out;
    out << "NFS Rivals b2v10 | snapshot=" << snapshot.sequence << " catalog=" << snapshot.catalogRevision
        << " tick_ms=" << snapshot.sampledAtMs << "\n";
    out << "identity=" << (snapshot.identity.valid ? "valid" : "blocked")
        << " process=" << snapshot.identity.process << " sha256=" << snapshot.identity.sha256
        << " image_size=" << Hex(snapshot.identity.imageSize) << "\n";
    out << "status=" << snapshot.status << "\n";
    if (!snapshot.catalog) return out.str();
    out << "catalog=" << Utf8(snapshot.catalog->path) << "\n";
    for (size_t i = 0; i < snapshot.catalog->fields.size(); ++i) {
        const auto& field = snapshot.catalog->fields[i];
        const Reading empty;
        const auto& reading = i < snapshot.readings.size() ? snapshot.readings[i] : empty;
        out << "\n[" << field.id << "] " << field.label << " group=" << field.group
            << " semantic=" << field.semantic << " enabled=" << field.enabled
            << " writable=" << CanWriteMoney(field) << "\npath=" << PathText(field)
            << "\nvalue=" << ValueText(field, reading) << " address="
            << (reading.address ? Hex(*reading.address) : "unavailable") << "\n";
        for (size_t hop = 0; hop < reading.hops.size(); ++hop) {
            const auto& item = reading.hops[hop];
            out << "hop=" << hop + 1 << " D(" << Hex(item.source) << ")="
                << (item.pointer ? Hex(*item.pointer) : "unavailable") << SignedHex(item.offset)
                << " -> " << (item.next ? Hex(*item.next) : "unavailable") << " " << item.error << "\n";
        }
        out << "reason=" << field.reason << "\nprovenance=" << field.provenance
            << "\nerror=" << reading.error << "\n";
    }
    return out.str();
}

} // namespace nfsmod::telemetry
