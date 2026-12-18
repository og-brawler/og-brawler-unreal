// SPDX-License-Identifier: BUSL-1.1
// docs/BrawlerCompositionUImpl-rationale.md · docs/BrawlerCompositionUImpl-guards.md

#pragma once

#include "OGBrawler/BrawlerComposition.h"

#include <type_traits>

using BrawlerCompositionUImpl = BrawlerComposition<EngineTraits>;

static_assert(std::is_same_v<BrawlerCompositionUImpl::Manager,
	SimulationManager<
		SimulationIntegrationExecutor<simulatableBrawler::StaticData, EngineTraits::BodyAdapter, EngineTraits::QueryAdapter,
			SimulatableBrawler>,
		SimulationNetSync<SimulatableBrawler>,
		SimulationInputResolution<SimulatableBrawler>,
		SimulationReconciliation<SimulatableBrawler>,
		BrawlerCompositionUImpl::SystemsExec,
		SimulationObjectStorage<SimulatableBrawler>,
		simulatableBrawler::StaticData>>,
	"BrawlerCompositionUImpl::Manager must be the simulation manager it was before og-brawler-bevy task 1: the integration "
	"executor over the Unreal engine traits' adapters, the three peers and the storage over the brawler, the composition's "
	"own systems executor (BrawlerCompositionUImpl::SystemsExec, whose systems list og-brawler-tests' "
	"BrawlerCompositionTest.cpp pins for every engine; this header's Systems and SystemsExec asserts pinned it here until "
	"og-brawler-feature-separation task G2c deleted them) and the brawler's static data.");
