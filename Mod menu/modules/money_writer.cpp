// ============================================================================
// nfsmod — módulo DINHEIRO: escrita — implementação
//
// Mesmas cadeias e robustez do leitor (nulo em cada passo; SEH em toda
// leitura/escrita). Antes de escrever, valida faixa do valor e plausibilidade
// do endereço final. A escrita é verificada por releitura imediata: só retorna
// true se o valor lido de volta for igual ao escrito. Log [b2w] em toda
// tentativa, com endereço, valor anterior, valor escrito e valor re-lido.
// ============================================================================
#include "money_writer.h"

#include "money_reader.h"
#include "../core/log.h"

#include <windows.h>
#include <cstdio>

namespace nfsmod {
namespace {

// Constantes idênticas às do money_reader.cpp (fonte: offsets_dinheiro.md).
constexpr std::uint64_t kBaseOffset      = 0x1D964E8;
constexpr std::uint64_t kPrefix[]        = { kBaseOffset, 0x70, 0x90, 0x00 };
constexpr std::uint64_t kSaldoFinal      = 0x718;
constexpr std::uint64_t kCopiaFinal      = 0x720;
constexpr std::uint64_t kCorridaFinal    = 0x6D8;
constexpr std::uint64_t kMinValidAddress = 0x10000;

bool SafeRead64(std::uint64_t addr, std::uint64_t* out) {
    if (addr < kMinValidAddress) return false;
    __try {
        *out = *reinterpret_cast<volatile std::uint64_t*>(addr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeRead32(std::uint64_t addr, std::int32_t* out) {
    if (addr < kMinValidAddress) return false;
    __try {
        *out = *reinterpret_cast<volatile std::int32_t*>(addr);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool SafeWrite32(std::uint64_t addr, std::int32_t value) {
    if (addr < kMinValidAddress) return false;
    __try {
        *reinterpret_cast<volatile std::int32_t*>(addr) = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Resolve o prefixo comum até C e aplica o offset final.
std::uint64_t Resolve(std::uint64_t finalOffset, bool* ok) {
    *ok = false;
    const std::uint64_t base = GameBase();
    if (base == 0) return 0;

    std::uint64_t cur = base + kPrefix[0];
    for (size_t i = 1; i < sizeof(kPrefix) / sizeof(kPrefix[0]); ++i) {
        std::uint64_t next = 0;
        if (!SafeRead64(cur, &next) || next == 0 || next < kMinValidAddress) return 0;
        cur = next + kPrefix[i];
    }
    cur += finalOffset;
    if (cur < kMinValidAddress) return 0;
    *ok = true;
    return cur;
}

bool WriteMoney(std::uint64_t finalOffset, const char* nome,
                std::int32_t value, std::uint64_t* addrOut) {
    if (value < kMoneyMin || value > kMoneyMax) {
        log::Info("[b2w] %s: valor %d fora da faixa [%d,%d] - nada foi escrito",
                  nome, static_cast<int>(value), kMoneyMin, kMoneyMax);
        return false;
    }

    bool ok = false;
    const std::uint64_t addr = Resolve(finalOffset, &ok);
    if (!ok) {
        log::Info("[b2w] %s: cadeia nao resolveu - nada foi escrito", nome);
        return false;
    }

    std::int32_t antes = 0;
    const bool leuAntes = SafeRead32(addr, &antes);
    const bool escreveu = SafeWrite32(addr, value);
    std::int32_t depois = 0;
    const bool releu = SafeRead32(addr, &depois);
    const bool verificado = (escreveu && releu && (depois == value));

    char linha[224];
    _snprintf_s(linha, sizeof(linha), _TRUNCATE,
        "[b2w] %s: endereco=0x%llX antes=%d escrito=%d depois=%d resultado=%s "
        "(escrita de runtime: pode ser reassumida pela engine)",
        nome,
        static_cast<unsigned long long>(addr),
        (leuAntes ? static_cast<int>(antes) : -1),
        static_cast<int>(value),
        (releu ? static_cast<int>(depois) : -1),
        (verificado ? "OK" : (escreveu ? "ESCREVEU-MAS-NAO-VERIFICOU" : "FALHOU")));
    log::Info("%s", linha);

    if (addrOut) *addrOut = addr;
    return verificado;
}

} // namespace

bool WriteGaragemMoney(std::int32_t value, std::uint64_t* addrOut) {
    return WriteMoney(kSaldoFinal, "garagem(0x718)", value, addrOut);
}

bool WriteSaldoCopiaMoney(std::int32_t value, std::uint64_t* addrOut) {
    return WriteMoney(kCopiaFinal, "copia(0x720)", value, addrOut);
}

bool WriteCorridaMoney(std::int32_t value, std::uint64_t* addrOut) {
    return WriteMoney(kCorridaFinal, "corrida(0x6D8)", value, addrOut);
}

} // namespace nfsmod
