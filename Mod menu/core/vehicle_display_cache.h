#pragma once
#include "../modules/esp_service.h"
#include <algorithm>

namespace nfsmod::esp {
// UI-only retention: never refresh the timestamp of a retained observation.
class VehicleDisplayCache {
public:
    const Snapshot& Update(const std::shared_ptr<const Snapshot>& incoming, std::uint64_t now) {
        // The worker can publish after the frame captured `now`. Defer that
        // snapshot without consuming it; the next frame must still import it.
        bool ready=incoming && incoming->at<=now;
        if (ready) for (const auto& entity:incoming->entities)
            if (entity.observedAt>now) { ready=false; break; }
        if (ready && incoming!=last_) {
            last_=incoming;
            if (incoming->managerIdentity && incoming->managerIdentity!=display_.managerIdentity)
                display_=Snapshot{};
            if (incoming->managerIdentity) {
                display_.managerIdentity=incoming->managerIdentity;
                display_.cameraValid=incoming->cameraValid;
                display_.cameraPose=incoming->cameraPose;
                display_.cameraFov=incoming->cameraFov;
                display_.cameraHeadingValid=incoming->cameraHeadingValid;
                display_.cameraForward=incoming->cameraForward;
                display_.viewProjection=incoming->viewProjection;
                display_.selectionValidated=incoming->selectionValidated;
                for (auto& old:display_.entities) old.selected=false;
                for (auto entity:incoming->entities) {
                    auto found=std::find_if(display_.entities.begin(),display_.entities.end(),
                        [&](const auto& old) { return old.slot==entity.slot; });
                    if (!entity.observedAt) entity.observedAt=incoming->at;
                    if (entity.selected) {
                        display_.selectionValidated=incoming->selectionValidated;
                    }
                    if (found==display_.entities.end()) display_.entities.push_back(entity);
                    else *found=entity;
                }
            }
        }
        auto& entities=display_.entities;
        entities.erase(std::remove_if(entities.begin(),entities.end(),[&](const auto& entity) {
            return now<entity.observedAt || now-entity.observedAt>=250;
        }),entities.end());
        display_.at=0;
        for (const auto& entity:entities) display_.at=(std::max)(display_.at,entity.observedAt);
        return display_;
    }
private:
    Snapshot display_;
    std::shared_ptr<const Snapshot> last_;
};
}
