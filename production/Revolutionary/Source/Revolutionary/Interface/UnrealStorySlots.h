#pragma once
#include "CoreMinimal.h"
#include "Kismet/GameplayStatics.h"
#include "StoryJournal.h"

namespace rev::disk {
// Isolated from both Revolutionary_Slice_* and the standalone preview.
// A custom prefix is used only for transient automation slots.
class UnrealStorySlots {
    FString Prefix;

  public:
    explicit UnrealStorySlots(FString InPrefix = TEXT("Revolutionary_Workforce_v1_"))
        : Prefix(MoveTemp(InPrefix)) {}
    FString slot(int index) const { return Prefix + (index ? TEXT("B") : TEXT("A")); }
    Record read(int index) const {
        const FString Name = slot(index);
        TArray<uint8> Bytes;
        if (!UGameplayStatics::DoesSaveGameExist(Name, 0))
            return {};
        if (!UGameplayStatics::LoadDataFromSlot(Bytes, Name, 0))
            return {Status::Unreadable, 0, {}};
        if (Bytes.Num() <= 0 || Bytes.Num() > static_cast<int32>(MaxBody + Header))
            return {Status::Invalid, 0, {}};
        return unpack(std::string(reinterpret_cast<const char *>(Bytes.GetData()), Bytes.Num()));
    }
    bool write(int index, const std::string &data) const {
        if (data.empty() || data.size() > MaxBody + Header)
            return false;
        TArray<uint8> Bytes;
        Bytes.Append(reinterpret_cast<const uint8 *>(data.data()), static_cast<int32>(data.size()));
        return UGameplayStatics::SaveDataToSlot(Bytes, slot(index), 0);
    }
};
inline Result saveStory(const Story &state) {
    if (!IsInGameThread())
        return Result::IoError;
    UnrealStorySlots slots;
    return StoryJournal<UnrealStorySlots>(slots).save(state);
}
inline Result loadStory(Story &state, bool previous) {
    if (!IsInGameThread())
        return Result::IoError;
    UnrealStorySlots slots;
    if (slots.read(0).status==Status::Missing && slots.read(1).status==Status::Missing) {
        UnrealStorySlots legacy(TEXT("Revolutionary_ReturnFare_v1_"));
        return StoryJournal<UnrealStorySlots>(legacy).restore(state, previous);
    }
    return StoryJournal<UnrealStorySlots>(slots).restore(state, previous);
}
} // namespace rev::disk
