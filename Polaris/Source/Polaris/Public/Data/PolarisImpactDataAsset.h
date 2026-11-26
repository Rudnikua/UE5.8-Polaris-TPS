#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Chaos/ChaosEngineInterface.h"
#include "PolarisImpactDataAsset.generated.h"

class UNiagaraSystem;
class USoundBase;

USTRUCT(BlueprintType)
struct FPolarisSurfaceImpact
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Impact")
	TObjectPtr<UNiagaraSystem> ImpactVFX;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Impact")
	TObjectPtr<USoundBase> ImpactSound;
};

UCLASS(BlueprintType)
class POLARIS_API UPolarisImpactDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const FPolarisSurfaceImpact& GetImpactForSurface(EPhysicalSurface SurfaceType) const;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Impact")
	FPolarisSurfaceImpact DefaultImpact;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Polaris|Impact")
	TMap<TEnumAsByte<EPhysicalSurface>, FPolarisSurfaceImpact> SurfaceImpacts;
};