#pragma once
// ============================================================================
// nfsmod — módulo DINHEIRO (SOMENTE LEITURA)
//
// Fonte dos caminhos: cadeias informadas e validadas PELO USUÁRIO no Cheat
// Engine, corrigidas por leitura externa em 09/12/2026 (NFS14.exe x64
// FileVersion 1.4.0.0). Ver offsets/offsets_dinheiro.md para proveniência.
//
//   base    : "NFS14.exe" + 0x1D964E8
//   Garagem : base -> +0x70 -> +0x90 -> +0x00 -> +0x718  (int32, saldo)
//   Cópia   : base -> +0x70 -> +0x90 -> +0x00 -> +0x720  (int32, HUD)
//   Corrida : base -> +0x70 -> +0x90 -> +0x00 -> +0x6D8  (int32, HUD)
//
// O offset final antigo 0x6D8 da "garagem" (sem o +0x00) lê 0 nesta build
// e foi descartado. A cadeia 0x718 foi confirmada por créditos de corrida
// observados 1:1 no saldo (400 -> 600 -> 1000 -> 1500 etc.).
//
// Nenhum endereço é escrito por este módulo.
// ============================================================================
#include <cstdint>
#include <string>

namespace nfsmod {

struct MoneyReading {
    bool          available = false; // true = valor válido nesta amostragem
    std::int32_t  value     = 0;     // int32 lido no endereço final
    std::uint64_t finalAddress = 0;   // endereço resolvido (diagnóstico/log)
    std::string   error;             // motivo da indisponibilidade (vai ao log)
};

// Base do módulo principal do jogo. Retorna 0 se NFS14.exe não for encontrado.
// Deve ser chamada DENTRO do processo do jogo (DLL injetada).
std::uint64_t GameBase();

// SALDO DA GARAGEM (tela do abrigo) — offset final 0x718.
MoneyReading ReadGaragemMoney();

// DINHEIRO DE CORRIDA (HUD durante a corrida) — offset final 0x6D8.
MoneyReading ReadCorridaMoney();

// CÓPIA DO HUD DA CORRIDA — offset final 0x720 (diagnóstico/espelhos).
MoneyReading ReadSaldoCopiaMoney();

// Snapshot por amostragem: resolve o prefixo uma vez; nao e atomico com o jogo.
struct MoneySnapshot {
    MoneyReading garagem;
    MoneyReading corrida;
    MoneyReading copia;
};
MoneySnapshot ReadMoneySnapshot();

// DIAGNOSTICO (somente leitura): procura um valor int32 em janelas de +-2048
// bytes ao redor dos objetos das cadeias e devolve os achados em `out`.
// Retorna a quantidade de achados (max 20). NAO escreve em memória.
int ScanMoneyValue(std::int32_t value, char* out, size_t outLen);

} // namespace nfsmod
