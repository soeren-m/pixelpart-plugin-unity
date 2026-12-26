#ifndef PIXELPART_UNITY_EFFECT_RUNTIME_H
#define PIXELPART_UNITY_EFFECT_RUNTIME_H

#include "pixelpart-runtime/types/Types.h"
#include "pixelpart-runtime/types/Id.h"
#include "pixelpart-runtime/effect/Transform.h"
#include "pixelpart-runtime/effect/ParticleEmissionPair.h"
#include "pixelpart-runtime/effect/ShaderGraphSpecification.h"
#include "pixelpart-runtime/asset/EffectAsset.h"
#include "pixelpart-runtime/engine/EffectEngine.h"
#include "pixelpart-runtime/vertex/ParticleVertexGenerator.h"
#include "pixelpart-runtime/vertex/VertexDataBufferDimensions.h"
#include "pixelpart-runtime/platform/ThreadPool.h"
#include <memory>
#include <vector>
#include <unordered_map>
#include <random>

namespace pixelpart_unity {
extern pixelpart::ShaderGraphSpecification shaderGraphSpecificationBiRP;
extern pixelpart::ShaderGraphSpecification shaderGraphSpecificationURP;
extern pixelpart::ShaderGraphSpecification shaderGraphSpecificationHDRP;

extern std::shared_ptr<pixelpart::ThreadPool> threadPool;
extern std::mt19937 rng;

struct EffectResource {
	pixelpart::EffectAsset effectAsset;
};

struct EffectRuntime {
	pixelpart::EffectAsset effectAsset;
	std::unique_ptr<pixelpart::EffectEngine> effectEngine;
	pixelpart::Transform transform;
	pixelpart::float_t simulationTime = 0.0;
	std::vector<pixelpart::Id> invokedEventIds;

	std::unordered_map<pixelpart::ParticleEmissionPair,
		std::unique_ptr<pixelpart::ParticleVertexGenerator>> vertexGenerators;
	std::unordered_map<pixelpart::ParticleEmissionPair,
		pixelpart::VertexDataBufferDimensions> vertexBufferDimensions;
};
}

#endif
