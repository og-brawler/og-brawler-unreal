// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerDebugPresenterComponent-rationale.md · docs/OGBrawlerDebugPresenterComponent-guards.md

#pragma once

#include "CoreMinimal.h"
#include "OGBrawler/CharacterVisualizationData.h"
#include "OGBrawlerPresentationUnreal/OGBrawlerPresenterComponent.h"

#include "OGBrawlerDebugPresenterComponent.generated.h"

class IOGBrawlerPresenter;
class UOGBrawlerInputCollectionComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UProceduralMeshComponent;

UCLASS()
class UOGBrawlerDebugPresenterComponent : public UOGBrawlerPresenterComponent
{
	GENERATED_BODY()

public:
	UOGBrawlerDebugPresenterComponent();

	static IOGBrawlerPresenter& Presenter();

	void SetBrawlerColor(const FLinearColor& Color);

	virtual void Present(const brawlerPresentation::PresentationInput&, float) override;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void OnRegister() override;

	virtual void OnComponentDestroyed(bool bDestroyingHierarchy) override;

private:
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Visualization")
	UProceduralMeshComponent* HumanoidMesh = nullptr;

	UPROPERTY()
	UMaterialInterface* HumanoidBaseMaterial = nullptr;

	UPROPERTY(Transient)
	UMaterialInstanceDynamic* HumanoidColorMID = nullptr;

	UPROPERTY(Transient)
	UOGBrawlerInputCollectionComponent* InputCollection = nullptr;

	FLinearColor BrawlerColor = FLinearColor::White;

	HumanoidVisualization m_humanoidViz;

	void RebuildHumanoidMesh();

	void TurnToAim();

	void ApplyBrawlerColor();
};
