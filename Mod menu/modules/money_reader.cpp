// ============================================================================
// nfsmod — módulo DINHEIRO (SOMENTE LEITURA) — implementação
//
// Regras de robustez (exigência do projeto):
// - Verificação de nulo em CADA passo da cadeia; passo inválido -> "indisponível".
// - Leituras protegidas por SEH (__try/__except): exceção nunca escapa.
// - Nenhuma escrita em memória neste módulo.
// ============================================================================
#include "money_reader.h"

#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>

namespace nfsmod {
namespace {

// ---------------------------------------------------------------------------
// Constantes — ver offsets/offsets_dinheiro.md (build 1.4.0.0).
// offsets[0] é o offset na base do módulo; cada passo seguinte é
// (deref do ponteiro atual) + offset. O último passo NÃO é dereferenciado.
//
// Proveniência: cadeias validadas no CE pelo usuário, corrigidas em
// 09/12/2026 por leitura externa (créditos 1:1 no saldo).
// ---------------------------------------------------------------------------
constexpr std::uint64_t kBaseOffset   = 0x1D964E8;
constexpr std::uint64_t kPrefix[]     = { kBaseOffset, 0x70, 0x90, 0x00 };
constexpr std::uint64_t kSaldoFinal   = 0x718;
constexpr std::uint64_t kCopiaFinal   = 0x720;
constexpr std::uint64_t kCorridaFinal = 0x6D8;

// Endereços abaixo disso são considerados inválidos (nulo/lixo de baixa faixa).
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

std::string Hex(std::uint64_t v) {
    char buf[32];
    sprintf_s(buf, sizeof(buf), "0x%llX", static_cast<unsigned long long>(v));
    return buf;
}

// Resolve o prefixo comum até C (objeto que contém os três campos finais).
bool ResolveCommon(std::uint64_t* outC, std::string* error) {
    const std::uint64_t base = GameBase();
    if (base == 0) {
        *error = "[dinheiro] módulo NFS14.exe não encontrado (GetModuleHandle)";
        return false;
    }

    std::uint64_t cur = base + kPrefix[0];
    for (size_t i = 1; i < sizeof(kPrefix) / sizeof(kPrefix[0]); ++i) {
        std::uint64_t next = 0;
        if (!SafeRead64(cur, &next)) {
            *error = "[dinheiro] falha de leitura do ponteiro em " + Hex(cur) +
                     " (passo " + std::to_string(i) + ")";
            return false;
        }
        if (next == 0 || next < kMinValidAddress) {
            *error = "[dinheiro] ponteiro nulo/invalido em " + Hex(cur) +
                     " (passo " + std::to_string(i) + ")";
            return false;
        }
        cur = next + kPrefix[i];
    }
    *outC = cur;
    return true;
}

MoneyReading ReadAt(std::uint64_t C, std::uint64_t finalOffset, const char* nome) {
    MoneyReading r;
    const std::uint64_t addr = C + finalOffset;
    std::int32_t v = 0;
    if (!SafeRead32(addr, &v)) {
        r.error = std::string("[") + nome + "] falha ao ler int32 em " + Hex(addr);
        return r;
    }

    r.available    = true;
    r.finalAddress = addr;
    r.value        = v;
    return r;
}

MoneyReading ReadFinal(std::uint64_t finalOffset, const char* nome) {
    std::uint64_t C = 0;
    std::string erro;
    if (!ResolveCommon(&C, &erro)) {
        MoneyReading r;
        r.error = erro;
        return r;
    }
    return ReadAt(C, finalOffset, nome);
}

} // namespace

std::uint64_t GameBase() {
    const HMODULE h = GetModuleHandleW(L"NFS14.exe");
    return h ? reinterpret_cast<std::uint64_t>(h) : 0;
}

MoneyReading ReadGaragemMoney() { return ReadFinal(kSaldoFinal, "garagem"); }

MoneyReading ReadCorridaMoney() { return ReadFinal(kCorridaFinal, "corrida"); }

MoneyReading ReadSaldoCopiaMoney() { return ReadFinal(kCopiaFinal, "copia"); }

MoneySnapshot ReadMoneySnapshot() {
    MoneySnapshot snapshot;
    std::uint64_t C = 0;
    std::string erro;
    if (!ResolveCommon(&C, &erro)) {
        snapshot.garagem.error = erro;
        snapshot.corrida.error = erro;
        snapshot.copia.error = erro;
        return snapshot;
    }
    snapshot.garagem = ReadAt(C, kSaldoFinal, "garagem");
    snapshot.corrida = ReadAt(C, kCorridaFinal, "corrida");
    snapshot.copia = ReadAt(C, kCopiaFinal, "copia");
    return snapshot;
}

int ScanMoneyValue(std::int32_t value, char* out, size_t outLen) {
    if (outLen > 0) out[0] = '\0';
    std::uint64_t C = 0;
    std::string erro;
    if (!ResolveCommon(&C, &erro)) {
        strcpy_s(out, outLen, erro.c_str());
        return 0;
    }

    int achados = 0;
    std::string res;
    const std::uint64_t alvos[3] = { C + kSaldoFinal, C + kCopiaFinal, C + kCorridaFinal };
    const char* nomes[3] = { "saldo+0x718", "copia+0x720", "corrida+0x6D8" };

    for (int k = 0; k < 3; ++k) {
        for (long long off = -2048; off <= 2048 && achados < 20; off += 4) {
            const std::int64_t alvo = static_cast<std::int64_t>(alvos[k]) + off;
            if (alvo < static_cast<std::int64_t>(kMinValidAddress)) continue;
            std::int32_t v = 0;
            if (SafeRead32(static_cast<std::uint64_t>(alvo), &v) && v == value) {
                char linha[96];
                sprintf_s(linha, sizeof(linha), "%s%+.3X = %d | ",
                          nomes[k], static_cast<int>(off), static_cast<int>(v));
                res += linha;
                ++achados;
            }
        }
    }

    strncpy_s(out, outLen, res.c_str(), _TRUNCATE);
    return achados;
}

} // namespace nfsmod
