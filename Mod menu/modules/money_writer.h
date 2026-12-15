#pragma once
// ============================================================================
// nfsmod — módulo DINHEIRO: ESCRITA (FASE 7 — primeiro módulo de escrita)
//
// Portão: aberto pelo usuário em 2026-12-08, SOMENTE para o dinheiro
// (garagem, cópia e corrida), como teste. Cada escrita é individual,
// disparada por um clique em "Aplicar" no painel; nunca em loop, nunca no
// arraste do slider.
//
// Cadeias corrigidas em 09/12/2026 — ver offsets/offsets_dinheiro.md.
// Toda tentativa é registrada no log com a tag [b2w] (antes/escrito/depois).
//
// LIMITAÇÃO CONHECIDA: escrita direta nos campos de runtime é temporária;
// a engine reassume o valor em menos de 300 ms ou em eventos (prisão,
// transição de garagem). Persistência real exige hook na função de escrita.
// ============================================================================
#include <cstdint>

namespace nfsmod {

// Valores aceitos na escrita (evita escrever lixo em campos de ponteiro).
constexpr std::int32_t kMoneyMin = 0;
constexpr std::int32_t kMoneyMax = 2'000'000'000; // 2 bilhões, cabe em int32

// Escreve o valor (int32) no SALDO DA GARAGEM (offset final 0x718).
// Retorna true somente se: valor válido, cadeia resolveu, escrita OK e
// releitura confirmou. addrOut (opcional) recebe o endereço final usado.
bool WriteGaragemMoney(std::int32_t value, std::uint64_t* addrOut = nullptr);

// O mesmo para a CÓPIA DO HUD (offset final 0x720).
bool WriteSaldoCopiaMoney(std::int32_t value, std::uint64_t* addrOut = nullptr);

// O mesmo para o DINHEIRO DE CORRIDA (offset final 0x6D8).
bool WriteCorridaMoney(std::int32_t value, std::uint64_t* addrOut = nullptr);

} // namespace nfsmod
