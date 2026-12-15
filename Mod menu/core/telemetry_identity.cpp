#include "telemetry_identity.h"
#include "telemetry_memory.h"

#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <vector>

namespace nfsmod::telemetry {
namespace {

std::string BaseName(const std::wstring& path) {
    const auto slash = path.find_last_of(L"\\/");
    std::string name = Utf8(path.substr(slash == std::wstring::npos ? 0 : slash + 1));
    for (auto& c : name) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return name;
}

bool DiskPe(HANDLE file, DWORD& imageSize) {
    LARGE_INTEGER offset{};
    if (!SetFilePointerEx(file, offset, nullptr, FILE_BEGIN)) return false;
    IMAGE_DOS_HEADER dos{};
    DWORD n = 0;
    if (!ReadFile(file, &dos, sizeof(dos), &n, nullptr) || n != sizeof(dos) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < sizeof(dos) || dos.e_lfanew > 0x100000)
        return false;
    offset.QuadPart = dos.e_lfanew;
    IMAGE_NT_HEADERS64 nt{};
    if (!SetFilePointerEx(file, offset, nullptr, FILE_BEGIN) ||
        !ReadFile(file, &nt, sizeof(nt), &n, nullptr) || n != sizeof(nt) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC) return false;
    imageSize = nt.OptionalHeader.SizeOfImage;
    return true;
}

bool Sha256(HANDLE file, std::string& hash) {
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE state = nullptr;
    if (BCryptOpenAlgorithmProvider(&algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0) return false;
    bool ok = false;
    DWORD objectSize = 0, count = 0;
    std::vector<unsigned char> object;
    std::vector<unsigned char> buffer(65536);
    unsigned char digest[32]{};
    do {
        if (BCryptGetProperty(algorithm, BCRYPT_OBJECT_LENGTH,
            reinterpret_cast<PUCHAR>(&objectSize), sizeof(objectSize), &count, 0) < 0) break;
        object.resize(objectSize);
        if (BCryptCreateHash(algorithm, &state, object.data(), objectSize, nullptr, 0, 0) < 0) break;
        LARGE_INTEGER offset{};
        if (!SetFilePointerEx(file, offset, nullptr, FILE_BEGIN)) break;
        bool readOk = true;
        for (;;) {
            DWORD n = 0;
            if (!ReadFile(file, buffer.data(), static_cast<DWORD>(buffer.size()), &n, nullptr)) {
                readOk = false;
                break;
            }
            if (!n) break;
            if (BCryptHashData(state, buffer.data(), n, 0) < 0) { readOk = false; break; }
        }
        if (!readOk || BCryptFinishHash(state, digest, sizeof(digest), 0) < 0) break;
        constexpr char hex[] = "0123456789abcdef";
        hash.reserve(64);
        for (const auto byte : digest) { hash += hex[byte >> 4]; hash += hex[byte & 15]; }
        ok = true;
    } while (false);
    if (state) BCryptDestroyHash(state);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    return ok;
}

Identity Inspect(void*& retainedFile) {
    Identity identity;
    identity.inspected = true;
    const auto fail = [&](const char* error) { identity.error = error; return identity; };
    wchar_t path[32768]{};
    const HMODULE module = GetModuleHandleW(nullptr);
    const DWORD n = GetModuleFileNameW(module, path, 32768);
    if (!module || !n || n >= 32768) return fail("Caminho do executavel indisponivel");
    identity.process = BaseName(path);
    if (identity.process != "nfs14.exe" || GetModuleHandleW(L"NFS14.exe") != module)
        return fail("Processo principal nao e NFS14.exe");
    identity.moduleBase = reinterpret_cast<std::uint64_t>(module);
    IMAGE_DOS_HEADER dos{};
    IMAGE_NT_HEADERS64 nt{};
    std::string error;
    if (!ReadLocalMemory(nullptr, identity.moduleBase, &dos, sizeof(dos), error) ||
        dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew < sizeof(dos) || dos.e_lfanew > 0x100000 ||
        !ReadLocalMemory(nullptr, identity.moduleBase + dos.e_lfanew, &nt, sizeof(nt), error) ||
        nt.Signature != IMAGE_NT_SIGNATURE || nt.FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64 ||
        nt.OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
        return fail("PE carregado invalido: exige AMD64/PE32+");
    identity.imageSize = nt.OptionalHeader.SizeOfImage;
    if (identity.imageSize != kKnownImageSize) return fail("SizeOfImage carregado nao corresponde");
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) return fail("Executavel nao pode ser bloqueado para validar SHA-256");
    DWORD diskSize = 0;
    const bool ok = DiskPe(file, diskSize) && diskSize == identity.imageSize && Sha256(file, identity.sha256) &&
        identity.sha256 == kKnownSha256;
    if (!ok) {
        CloseHandle(file);
        return fail("PE/SHA-256 do arquivo nao corresponde ao executavel conhecido");
    }
    retainedFile = file;
    identity.valid = true;
    return identity;
}

} // namespace

IdentityCache::~IdentityCache() {
    if (file_) CloseHandle(static_cast<HANDLE>(file_));
}

Identity IdentityCache::Check(const Catalog& catalog) {
    if (!checked_) {
        identity_ = Inspect(file_);
        checked_ = true;
    }
    Identity result = identity_;
    if (!catalog.valid || catalog.sha256 != kKnownSha256 || catalog.imageSize != result.imageSize ||
        catalog.process != "NFS14.exe") {
        result.valid = false;
        result.error = "Catalogo nao corresponde a identidade validada";
    }
    return result;
}

} // namespace nfsmod::telemetry
