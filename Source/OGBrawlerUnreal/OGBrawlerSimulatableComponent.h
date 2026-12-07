// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerSimulatableComponent-rationale.md · docs/OGBrawlerSimulatableComponent-guards.md

#pragma once

#include "CoreMinimal.h"
#include "Logging/LogMacros.h"

#include "DVolume/DVolumeAsset.h"
#include "OGBrawler/Attacks/Radial/DAttackCircle.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSequence.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialSimulation.h"
#include "OGBrawler/Guard/DAttackGuardSimulation.h"
#include "OGBrawler/Attack/DAttackMachineSimulation.h"
#include "OGBrawler/SimulatableBrawlerTypes.h"
#include "OGBrawler/Attacks/Radial/DAttackRadialVisualization.h"
#include "OGBrawler/Attacks/Projectile/BrawlerProjectileVisualization.h"
#include "OGBrawler/Attacks/Radial/DAttackTargetVisualization.h"
#include "OGBrawler/Attacks/Radial/DAttackTargetVisualizationTwo.h"
#include "OGBrawler/Attacks/Radial/DAttackAimVisualization.h"
#include "OGBrawler/Attacks/Radial/DAttackBlockPredictionVisualization.h"
#include "OGBrawler/Presentation/BrawlerPresentation.h"
#include "OGBrawler/SimCharacterId.h"
#include "OGSimulation/SimulationFrame.h"

#include <functional>
#include <optional>
#include <vector>
#include "InputActionValue.h"

#include "OGSimulationUnreal/UESimulatableOwnerBinding.h"
#include "OGBrawlerUnreal/BrawlerSessionTraitsUImpl.h"
#include "OGSimulationUnreal/InputMappingUETranslator.h"
#include "OGBrawler/InputMapping/GameInputMapping.h"
#include "OGSimulation/SimulationQueues.h"

#include "OGBrawlerSimulatableComponent.generated.h"

class DAttackCircle;
class UInputAction;
class UEnhancedInputComponent;
class UOGBrawlerSimulatableComponent;
class UOGBrawlerInputCollectionComponent;
class AOGBrawlerSimulationManager;

extern template class UESimulatableOwnerBinding<UOGBrawlerSimulatableComponent, BrawlerSessionTraitsUImpl>;

struct BrawlerVizGround
{
	glm::vec3 guardUp = simFrame::kUp;
	bool supported = false;
};

UCLASS(ClassGroup = DPhysics, BlueprintType, Blueprintable, EditInlineNew, meta = (BlueprintSpawnableComponent))
class UOGBrawlerSimulatableComponent : public UActorComponent, public UESimulatableOwnerBinding<UOGBrawlerSimulatableComponent, BrawlerSessionTraitsUImpl>
{
	GENERATED_BODY()
public:

	UOGBrawlerSimulatableComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());


	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override final;

	const simulatableBrawler::StaticData& getStaticData() const { return *m_staticData; }

	const UOGBrawlerInputCollectionComponent* getOwnerInputCollection() const { return m_ownerInputCollection; }

	std::optional<BrawlerVizGround> vizGround() const;


protected:
	virtual void BeginPlay();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend class UESimulatableOwnerBinding<UOGBrawlerSimulatableComponent, BrawlerSessionTraitsUImpl>;

	ueSimulatableOwnerRegistration::Initialization initializeWithManager(AOGBrawlerSimulationManager& manager, AActor& owner);
	ueSimulatableOwnerRegistration::ResolvedKey resolveRegistrationKey(AOGBrawlerSimulationManager& manager, bool isAuthority);
	UELatencyBudgetDiagnostics<BrawlerSessionTraitsUImpl>::InputProvider makeInputProvider(unsigned int key);
	SimulatableBrawler makeSimulatable();
	SimCharacterId simCharacterId() const;

	unsigned int storageKeyOfOwner() const;

	UOGBrawlerInputCollectionComponent* m_ownerInputCollection = nullptr;


	std::vector<QueryVolumeId> m_targetVisualizationVolumeIds;
	brawlerPresentation::BrawlerVizStates m_vizStates;

	std::optional<simulatableBrawler::StaticData> m_staticData;

};
