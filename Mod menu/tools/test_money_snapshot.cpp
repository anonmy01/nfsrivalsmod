// Teste offline: memoria sintetica; nao carrega nem acessa NFS14.exe.
#include <windows.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

static HMODULE testBase = nullptr;
static HMODULE WINAPI TestModuleBase(LPCWSTR) { return testBase; }
#define GetModuleHandleW TestModuleBase
#include "../modules/money_reader.cpp"
#undef GetModuleHandleW

static void Require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

int main() {
    try {
        std::vector<unsigned char> module(0x1D964E8 + 8);
        alignas(8) std::array<unsigned char, 0x800> a{}, b{}, c{};
        auto put64 = [](void* at, const void* value) {
            const auto address = reinterpret_cast<std::uint64_t>(value);
            std::memcpy(at, &address, sizeof(address));
        };
        auto put32 = [](void* at, std::int32_t value) {
            std::memcpy(at, &value, sizeof(value));
        };
        testBase = reinterpret_cast<HMODULE>(module.data());
        put64(module.data() + 0x1D964E8, a.data());
        put64(a.data() + 0x70, b.data());
        put64(b.data() + 0x90, c.data());
        put32(c.data() + 0x718, 84122547);
        put32(c.data() + 0x6D8, 250);
        put32(c.data() + 0x720, 500);
        auto snapshot = nfsmod::ReadMoneySnapshot();
        Require(snapshot.garagem.available && snapshot.corrida.available && snapshot.copia.available,
                "snapshot valido indisponivel");
        Require(snapshot.garagem.value == 84122547 && snapshot.corrida.value == 250 &&
                snapshot.copia.value == 500, "valores divergentes");
        Require(snapshot.garagem.finalAddress == reinterpret_cast<std::uint64_t>(c.data() + 0x718),
                "endereco final divergente");
        Require(nfsmod::ReadGaragemMoney().value == snapshot.garagem.value &&
                nfsmod::ReadCorridaMoney().value == snapshot.corrida.value &&
                nfsmod::ReadSaldoCopiaMoney().value == snapshot.copia.value, "regressao leitores individuais");
        put64(a.data() + 0x70, nullptr);
        snapshot = nfsmod::ReadMoneySnapshot();
        Require(!snapshot.garagem.available && !snapshot.corrida.available && !snapshot.copia.available,
                "cadeia nula aceita");
        Require(!snapshot.garagem.error.empty() && snapshot.garagem.error == snapshot.copia.error,
                "falha comum nao propagada");
        void* inaccessible = VirtualAlloc(nullptr, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_NOACCESS);
        Require(inaccessible != nullptr, "VirtualAlloc falhou");
        put64(a.data() + 0x70, inaccessible);
        snapshot = nfsmod::ReadMoneySnapshot();
        VirtualFree(inaccessible, 0, MEM_RELEASE);
        Require(!snapshot.garagem.available, "leitura invalida escapou do SEH");
        testBase = nullptr;
        snapshot = nfsmod::ReadMoneySnapshot();
        Require(!snapshot.corrida.available, "modulo ausente aceito");
        std::puts("PASS: valores, enderecos, equivalencia, nulo, SEH e modulo ausente");
        return 0;
    } catch (const std::exception& ex) {
        std::fprintf(stderr, "FAIL: %s\n", ex.what());
        return 1;
    }
}
