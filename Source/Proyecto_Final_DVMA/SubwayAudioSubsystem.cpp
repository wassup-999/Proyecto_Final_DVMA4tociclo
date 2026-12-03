#include "SubwayAudioSubsystem.h"

#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
constexpr int32 SampleRate = 24000;
enum class ESubwaySound { Ambience, Button, Gas };

// Generate a mono PCM buffer. The procedural callback replenishes the queue
// for continuous emitters after Unreal consumes the first buffer.
USoundWaveProcedural* MakeSound(UObject* Outer, ESubwaySound Kind)
{
    const bool bLoop = Kind != ESubwaySound::Button;
    const int32 Count = bLoop ? SampleRate * 4 : SampleRate / 8;
    TArray<int16> Samples;
    Samples.SetNumUninitialized(Count);
    FRandomStream Random(2026);
    float FilteredNoise = 0.0f;
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const float Time = static_cast<float>(Index) / SampleRate;
        const float Noise = Random.FRandRange(-1.0f, 1.0f);
        FilteredNoise = 0.99f * FilteredNoise + 0.01f * Noise;
        const float Fade = FMath::Min(1.0f, FMath::Min(Index, Count - Index - 1) / 160.0f);
        float Value = 0.0f;
        switch (Kind)
        {
        case ESubwaySound::Ambience:
            Value = 0.14f * FMath::Sin(2.0f * PI * 47.0f * Time)
                + 0.06f * FMath::Sin(2.0f * PI * 63.0f * Time)
                + 0.45f * FilteredNoise;
            break;
        case ESubwaySound::Button:
            Value = 0.30f * FMath::Sin(2.0f * PI * 760.0f * Time)
                * FMath::Exp(-36.0f * Time);
            break;
        case ESubwaySound::Gas:
            Value = (Noise - FilteredNoise) * (0.20f + 0.05f * FMath::Sin(2.0f * PI * Time));
            break;
        }
        Samples[Index] = static_cast<int16>(Value * Fade * 32767.0f);
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(Outer);
    Wave->SetSampleRate(SampleRate);
    Wave->NumChannels = 1;
    Wave->Duration = bLoop ? INDEFINITELY_LOOPING_DURATION : static_cast<float>(Count) / SampleRate;
    Wave->SoundGroup = SOUNDGROUP_Default;
    Wave->bLooping = bLoop;
    const int32 ByteCount = Samples.Num() * sizeof(int16);
    Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), ByteCount);
    if (bLoop)
    {
        Wave->OnSoundWaveProceduralUnderflow.BindLambda(
            [Buffer = MoveTemp(Samples), ByteCount](USoundWaveProcedural* Sound, int32)
            {
                Sound->QueueAudio(reinterpret_cast<const uint8*>(Buffer.GetData()), ByteCount);
            });
    }
    return Wave;
}
}

void USubwayAudioSubsystem::OnWorldBeginPlay(UWorld& World)
{
    Super::OnWorldBeginPlay(World);
    const FName Level(*UGameplayStatics::GetCurrentLevelName(&World));
    const bool bGameplay = Level == TEXT("Lvl_FirstPerson");
    if ((!bGameplay && Level != TEXT("UI_Lvl_BP")) || World.GetNetMode() == NM_DedicatedServer)
    {
        return;
    }

    UGameplayStatics::SpawnSound2D(&World, MakeSound(this, ESubwaySound::Ambience), 0.24f);
    World.GetTimerManager().SetTimer(MenuScan, this, &USubwayAudioSubsystem::BindMenuButtons, 0.2f, true);
    if (!bGameplay)
    {
        return;
    }

    // Resolve the zone class once so Blueprint subclasses also get an emitter.
    UClass* GasZoneClass = FindObject<UClass>(nullptr, TEXT("/Game/GamePlay/BP_GasHazardZone.BP_GasHazardZone_C"));
    if (!GasZoneClass)
    {
        return;
    }
    TArray<AActor*> GasZones;
    UGameplayStatics::GetAllActorsOfClass(&World, GasZoneClass, GasZones);
    for (AActor* Zone : GasZones)
    {
        USoundAttenuation* Attenuation = NewObject<USoundAttenuation>(this);
        Attenuation->Attenuation.bSpatialize = true;
        Attenuation->Attenuation.bAttenuate = true;
        Attenuation->Attenuation.AttenuationShapeExtents = FVector(150.0f, 0.0f, 0.0f);
        Attenuation->Attenuation.FalloffDistance = 850.0f;
        UGameplayStatics::SpawnSoundAttached(MakeSound(this, ESubwaySound::Gas),
            Zone->GetRootComponent(), NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset,
            true, 0.65f, 0.93f, 0.0f, Attenuation);
    }
}

void USubwayAudioSubsystem::BindMenuButtons()
{
    TArray<UUserWidget*> Widgets;
    UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, Widgets, UUserWidget::StaticClass(), true);
    const FName MainMenu(TEXT("BWP_MainMenu_C"));
    const FName GameOver(TEXT("WBP_GameOver_C"));
    for (UUserWidget* Widget : Widgets)
    {
        const FName WidgetClass = Widget->GetClass()->GetFName();
        if (!Widget->WidgetTree || (WidgetClass != MainMenu && WidgetClass != GameOver))
        {
            continue;
        }
        Widget->WidgetTree->ForEachWidget([this](UWidget* Child)
        {
            if (UButton* Button = Cast<UButton>(Child))
            {
                Button->OnHovered.AddUniqueDynamic(this, &USubwayAudioSubsystem::PlayButtonSound);
                Button->OnPressed.AddUniqueDynamic(this, &USubwayAudioSubsystem::PlayButtonSound);
            }
        });
    }
}

void USubwayAudioSubsystem::PlayButtonSound()
{
    // Each click needs its own procedural queue because playback consumes it.
    ButtonSound = MakeSound(this, ESubwaySound::Button);
    UGameplayStatics::PlaySound2D(this, ButtonSound, 0.42f, 1.0f, 0.0f, nullptr, nullptr, true);
}

void USubwayAudioSubsystem::Deinitialize()
{
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(MenuScan);
    }
    Super::Deinitialize();
}
