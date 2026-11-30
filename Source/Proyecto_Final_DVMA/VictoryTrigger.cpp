#include "VictoryTrigger.h"

#include "Blueprint/WidgetTree.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"

void UVictoryScreen::NativeOnInitialized()
{
    Super::NativeOnInitialized();

    UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
    UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>();
    Title->SetText(NSLOCTEXT("Victory", "Title", "VICTORIA"));
    Title->SetJustification(ETextJustify::Center);
    FSlateFontInfo Font = Title->GetFont();
    Font.Size = 64;
    Title->SetFont(Font);
    Background->SetBrushColor(FLinearColor::Black);
    Background->SetHorizontalAlignment(HAlign_Fill);
    Background->SetVerticalAlignment(VAlign_Center);
    Background->SetContent(Title);
    WidgetTree->RootWidget = Background;
    SetVisibility(ESlateVisibility::HitTestInvisible);
}

void AVictoryTrigger::BeginPlay()
{
    Super::BeginPlay();

    if (UBoxComponent* Box = FindComponentByClass<UBoxComponent>())
    {
        Box->SetGenerateOverlapEvents(true);
        Box->SetCollisionProfileName(TEXT("OverlapOnlyPawn"), true);
    }
}

void AVictoryTrigger::NotifyActorBeginOverlap(AActor* OtherActor)
{
    Super::NotifyActorBeginOverlap(OtherActor);

    APlayerController* Player = UGameplayStatics::GetPlayerController(this, 0);
    if (bTriggered || !Player || !OtherActor || OtherActor != Player->GetPawn())
    {
        return;
    }

    bTriggered = true;
    WinningPlayer = Player;
    Player->SetIgnoreMoveInput(true);
    Player->SetIgnoreLookInput(true);

    constexpr float FadeSeconds = 0.75f;
    if (APlayerCameraManager* Camera = Player->PlayerCameraManager)
    {
        Camera->StartCameraFade(0.0f, 1.0f, FadeSeconds, FLinearColor::Black, false, true);
    }
    GetWorldTimerManager().SetTimer(TransitionTimer, this, &AVictoryTrigger::ShowVictory, FadeSeconds);
}

void AVictoryTrigger::ShowVictory()
{
    if (APlayerController* Player = WinningPlayer.Get())
    {
        const TSubclassOf<UUserWidget> WidgetClass =
            VictoryWidgetClass ? VictoryWidgetClass.Get() : UVictoryScreen::StaticClass();
        if (UUserWidget* Screen = CreateWidget<UUserWidget>(Player, WidgetClass))
        {
            Screen->AddToViewport(1000);
        }
    }

    GetWorldTimerManager().SetTimer(TransitionTimer, this, &AVictoryTrigger::ReturnToMenu, 4.0f);
}

void AVictoryTrigger::ReturnToMenu()
{
    UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/FirstPerson/UI_Lvl_BP")));
}
