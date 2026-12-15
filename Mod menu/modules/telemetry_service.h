#pragma once
#include "../core/telemetry_types.h"

namespace nfsmod::telemetry {

bool StartWorker(); // Called on the overlay init thread, outside loader lock.
void SetUiDemand(bool visible); // Heartbeat only; performs no memory/catalog I/O.
void RequestStop(); // Nonblocking: safe for DLL_PROCESS_DETACH; never joins here.
std::shared_ptr<const Snapshot> TrySnapshot(); // Short try-lock; UI keeps prior pointer.
bool RequestReload();
bool RequestCopy(std::shared_ptr<const Snapshot> snapshot);
bool RequestExport(std::shared_ptr<const Snapshot> snapshot);
bool RequestMoneyWrite(const WriteRequest& request);
std::string SerializeSnapshot(const Snapshot& snapshot);

} // namespace nfsmod::telemetry
