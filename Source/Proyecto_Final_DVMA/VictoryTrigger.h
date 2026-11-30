#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/Actor.h"
#include "VictoryTrigger.generated.h"

class APlayerController;

UCLASS()
class PROYECTO_FINAL_DVMA_API UVictoryScreen : public UUserWidget
{
    GENERATED_BODY()

protected:
    virtual void NativeOnInitialized() override;
};

UCLASS(Blueprintable)
class PROYECTO_FINAL_DVMA_API AVictoryTrigger : public AActor
{
    GENERATED_BODY()

protected:
    virtual void BeginPlay() override;
    virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

    UPROPERTY(EditAnywhere, Category = "Victory")
    TSubclassOf<UUserWidget> VictoryWidgetClass;

private:
    void ShowVictory();
    void ReturnToMenu();

    TWeakObjectPtr<APlayerController> WinningPlayer;
    FTimerHandle TransitionTimer;
    bool bTriggered = false;
};
