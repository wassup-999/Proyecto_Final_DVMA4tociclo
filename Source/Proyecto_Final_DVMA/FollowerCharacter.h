#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "FollowerCharacter.generated.h"

UCLASS(Blueprintable)
class PROYECTO_FINAL_DVMA_API AFollowerCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AFollowerCharacter();

protected:
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category = "Following", meta = (ClampMin = "0"))
    float FollowDistance = 125.0f;

private:
    void FollowPlayer();

    FTimerHandle FollowTimer;
    TWeakObjectPtr<APawn> FollowTarget;
};
