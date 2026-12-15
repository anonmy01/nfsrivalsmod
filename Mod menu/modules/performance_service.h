#pragma once
#include "../core/performance_types.h"
#include <memory>
struct ID3D11Device;
namespace nfsmod::performance {
bool StartWorker(); // outside loader lock, before enabling Present
void RequestStop(); // atomic only; no joins or COM calls
void AttachDevice(ID3D11Device* device); // one-time AddRef handoff; worker queries adapter
void Heartbeat(bool demanded);
std::shared_ptr<const Snapshot> TrySnapshot();
}
