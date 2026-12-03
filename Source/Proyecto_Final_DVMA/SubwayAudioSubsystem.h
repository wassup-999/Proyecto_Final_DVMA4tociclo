#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "TimerManager.h"
#include "SubwayAudioSubsystem.generated.h"

class UButton;
class USoundWaveProcedural;

UCLASS()
class USubwayAudioSubsystem : public UWorldSubsystem
{
    GENERATED_BODY()

public:
    virtual void OnWorldBeginPlay(UWorld& World) override;
    virtual void Deinitialize() override;

private:
    void BindMenuButtons();
    UFUNCTION()
    void PlayButtonSound();

    UPROPERTY()
    TObjectPtr<USoundWaveProcedural> ButtonSound;

    FTimerHandle MenuScan;
};
