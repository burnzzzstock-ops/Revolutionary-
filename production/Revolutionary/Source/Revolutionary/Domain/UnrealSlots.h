#pragma once
#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "VillageCodec.h"

namespace rev::disk {
// Raw binary SaveGame slots. Keep the exact same bytes as the offline tool.
// Single local campaign, user 0. Invoke serially at a paused tick boundary.
class UnrealSlots {
    static FString name(int index) {
        return index ? TEXT("Revolutionary_Slice_B") : TEXT("Revolutionary_Slice_A");
    }
public:
    Record read(int index) const {
        const FString slot = name(index);
        TArray<uint8> data;
        if (!UGameplayStatics::DoesSaveGameExist(slot, 0)) return {};
        if (!UGameplayStatics::LoadDataFromSlot(data, slot, 0))
            return {Status::Unreadable, 0, {}};
        if (data.Num() <= 0 || data.Num() > static_cast<int32>(MaxBody + Header))
            return {Status::Invalid, 0, {}};
        return unpack(std::string(reinterpret_cast<const char*>(data.GetData()), data.Num()));
    }
    bool write(int index, const std::string& bytes) const {
        if (bytes.empty() || bytes.size() > MaxBody + Header) return false;
        TArray<uint8> data;
        data.Append(reinterpret_cast<const uint8*>(bytes.data()), static_cast<int32>(bytes.size()));
        return UGameplayStatics::SaveDataToSlot(data, name(index), 0);
    }
};
inline Result saveCampaign(const Village& live) {
    if (!IsInGameThread()) return Result::IoError;
    UnrealSlots slots;
    return VillageJournal<UnrealSlots>(slots).save(live);
}
inline Result loadCampaign(Village& live, bool previous = false) {
    if (!IsInGameThread()) return Result::IoError;
    UnrealSlots slots;
    return VillageJournal<UnrealSlots>(slots).restore(live, previous);
}
}
