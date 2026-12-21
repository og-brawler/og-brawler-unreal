// SPDX-License-Identifier: BUSL-1.1
// docs/OGBrawlerDebugPresenterComponent-rationale.md · docs/OGBrawlerDebugPresenterComponent-guards.md

#include "OGBrawlerDebugPresenterComponent.h"
#include "OGSimulation/CompilerControl.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Pawn.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent/Public/ProceduralMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "OGBrawler/Presentation/BrawlerPresentationInput.h"
#include "OGBrawlerPresentationUnreal/IOGBrawlerPresenter.h"
#include "OGBrawlerUnreal/HumanoidMeshBuilder.h"
#include "OGBrawlerUnreal/OGBrawlerInputCollectionComponent.h"
#include "OGSimulationUnreal/UEFrameConversion.h"
#include "OGSimulation/DMathUtil.h"
#include "OGSimulation/SimulationFrame.h"
#include "glm/mat4x4.hpp"

OGSIM_OPTIMIZE_OFF

namespace
{
	class FOGBrawlerDebugPresenter final : public IOGBrawlerPresenter
	{
	public:
		virtual FName GetId() const override { return FName(TEXT("debug")); }

		virtual int32 GetPriority() const override { return 0; }

		virtual UOGBrawlerPresenterComponent* CreateFor(APawn& Brawler) const override
		{
			return NewObject<UOGBrawlerDebugPresenterComponent>(&Brawler,
				MakeUniqueObjectName(&Brawler, UOGBrawlerDebugPresenterComponent::StaticClass(), TEXT("DebugPresenter")));
		}
	};
}

IOGBrawlerPresenter& UOGBrawlerDebugPresenterComponent::Presenter()
{
	static FOGBrawlerDebugPresenter presenter;
	return presenter;
}

UOGBrawlerDebugPresenterComponent::UOGBrawlerDebugPresenterComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicShapeMat(
		TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicShapeMat.Succeeded())
	{
		HumanoidBaseMaterial = BasicShapeMat.Object;
	}

	m_humanoidViz = humanoidVisualizationDefaults::buildDefault();
}

void UOGBrawlerDebugPresenterComponent::OnRegister()
{
	Super::OnRegister();
	if (AActor* const owner = GetOwner())
	{
		PrimaryComponentTick.TickGroup = owner->PrimaryActorTick.TickGroup;
		PrimaryComponentTick.AddPrerequisite(owner, owner->PrimaryActorTick);
	}
	InputCollection = GetOwner() != nullptr ? GetOwner()->FindComponentByClass<UOGBrawlerInputCollectionComponent>() : nullptr;
	ensureMsgf(InputCollection != nullptr, TEXT("UOGBrawlerDebugPresenterComponent on %s: the owner has no input collection; the humanoid keeps its rotation."),
		*GetNameSafe(GetOwner()));
	if (HumanoidMesh != nullptr)
		return;

	const UCapsuleComponent* const capsule = Cast<UCapsuleComponent>(GetAttachParent());
	ensureMsgf(capsule != nullptr, TEXT("UOGBrawlerDebugPresenterComponent on %s: the attach parent is not the brawler's capsule; the mesh is placed at the parent's origin."),
		*GetNameSafe(GetOwner()));
	const float capsuleHalfHeight = capsule != nullptr ? capsule->GetUnscaledCapsuleHalfHeight() : 0.f;

	HumanoidMesh = NewObject<UProceduralMeshComponent>(GetOwner(),
		MakeUniqueObjectName(GetOwner(), UProceduralMeshComponent::StaticClass(), TEXT("HumanoidMesh")));
	HumanoidMesh->SetupAttachment(this);
	// ⛔G-01  docs/OGBrawlerDebugPresenterComponent-guards.md
	static constexpr float kRideHeightMirror = 10.f;
	HumanoidMesh->SetRelativeLocation(FVector(0.f, 0.f, -(capsuleHalfHeight + kRideHeightMirror)));
	HumanoidMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HumanoidMesh->SetGenerateOverlapEvents(false);
	HumanoidMesh->RegisterComponent();

	RebuildHumanoidMesh();
}

void UOGBrawlerDebugPresenterComponent::OnComponentDestroyed(bool bDestroyingHierarchy)
{
	if (HumanoidMesh != nullptr)
	{
		HumanoidMesh->DestroyComponent();
		HumanoidMesh = nullptr;
	}
	Super::OnComponentDestroyed(bDestroyingHierarchy);
}

void UOGBrawlerDebugPresenterComponent::RebuildHumanoidMesh()
{
	static constexpr int32 LatSegs = 12;
	static constexpr int32 LonSegs = 16;

	UMaterialInterface* defaultMat = HumanoidBaseMaterial
		? HumanoidBaseMaterial
		: UMaterial::GetDefaultMaterial(MD_Surface);

	auto createSection = [this, defaultMat](int32 section, const HumanoidMeshBuilder::SectionGeometry& geo)
	{
		HumanoidMesh->CreateMeshSection_LinearColor(
			section,
			geo.vertices,
			geo.triangles,
			geo.normals,
			geo.uvs,
			geo.vertexColors,
			geo.tangents,
			/*bCreateCollision=*/false);
		HumanoidMesh->SetMaterial(section, defaultMat);
	};

	{
		HumanoidMeshBuilder::SectionGeometry geo;
		HumanoidMeshBuilder::buildEllipsoidSection(m_humanoidViz.head, LatSegs, LonSegs, geo);
		createSection(0, geo);
	}
	{
		HumanoidMeshBuilder::SectionGeometry geo;
		HumanoidMeshBuilder::buildEllipsoidSection(m_humanoidViz.torso, LatSegs, LonSegs, geo);
		createSection(1, geo);
	}
	{
		HumanoidMeshBuilder::SectionGeometry geo;
		HumanoidMeshBuilder::buildEllipsoidSection(m_humanoidViz.legs, LatSegs, LonSegs, geo);
		createSection(2, geo);
	}

	// ⛔G-02  docs/OGBrawlerDebugPresenterComponent-guards.md
	ApplyBrawlerColor();
}

void UOGBrawlerDebugPresenterComponent::SetBrawlerColor(const FLinearColor& Color)
{
	BrawlerColor = Color;
	ApplyBrawlerColor();
}

void UOGBrawlerDebugPresenterComponent::ApplyBrawlerColor()
{
	if (HumanoidMesh == nullptr) return;

	if (HumanoidColorMID == nullptr)
	{
		UMaterialInterface* baseMat = HumanoidBaseMaterial
			? HumanoidBaseMaterial
			: UMaterial::GetDefaultMaterial(MD_Surface);
		HumanoidColorMID = UMaterialInstanceDynamic::Create(baseMat, this);
		if (HumanoidColorMID == nullptr) return;
	}

	// ⛔G-03  docs/OGBrawlerDebugPresenterComponent-guards.md
	HumanoidColorMID->SetVectorParameterValue(TEXT("Color"), BrawlerColor);

	const int32 sectionCount = HumanoidMesh->GetNumSections();
	for (int32 section = 0; section < sectionCount; ++section)
	{
		HumanoidMesh->SetMaterial(section, HumanoidColorMID);
	}
}

void UOGBrawlerDebugPresenterComponent::Present(const brawlerPresentation::PresentationInput& Input, float)
{
	PresentedFacing = Input.facing * simFrame::kForward;
}

void UOGBrawlerDebugPresenterComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TurnToAim();
}

void UOGBrawlerDebugPresenterComponent::TurnToAim()
{
	if (HumanoidMesh == nullptr || InputCollection == nullptr)
		return;

	glm::vec3 worldAimDirection = InputCollection->buildAimDirection();

	glm::vec3 tmpAimInput = PresentedFacing;
	if (InputCollection->hasInputComponent())
		tmpAimInput = worldAimDirection;

	glm::mat4 humanoidAimRotationMatrix;
	constexpr glm::vec3 humanoidDefaultForward(0.f, 1.f, 0.f);
	constexpr glm::vec3 humanoidTurnAxis(0.f, 0.f, 1.f);
	constexpr float kMinHumanoidFacingHorizontalLength = 1e-3f;
	const glm::vec3 ueAim = ueNative::toGlm(ueFrame::directionToUe(tmpAimInput));
	const glm::vec3 ueHorizontalAim(ueAim.x, ueAim.y, 0.f);
	const float ueHorizontalAimLength = glm::length(ueHorizontalAim);
	const glm::vec3 humanoidFacing = ueHorizontalAimLength > kMinHumanoidFacingHorizontalLength
		? ueHorizontalAim / ueHorizontalAimLength
		: humanoidDefaultForward;
	dMathUtil::getRotationMatrix(humanoidDefaultForward, humanoidFacing, humanoidTurnAxis, humanoidAimRotationMatrix);
	HumanoidMesh->SetWorldRotation(ueNative::toFTransform(humanoidAimRotationMatrix).GetRotation());
}

OGSIM_OPTIMIZE_ON
