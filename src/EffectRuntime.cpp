#include "EffectRuntime.h"
#include "Common.h"
#include "Error.h"
#include "ShaderGraphSpecificationBiRP.h"
#include "ShaderGraphSpecificationURP.h"
#include "ShaderGraphSpecificationHDRP.h"
#include "pixelpart-runtime/math/Common.h"
#include "pixelpart-runtime/effect/Curve.h"
#include "pixelpart-runtime/effect/Effect.h"
#include "pixelpart-runtime/effect/Node.h"
#include "pixelpart-runtime/effect/ParticleType.h"
#include "pixelpart-runtime/effect/ParticleEmitter.h"
#include "pixelpart-runtime/effect/ComputeGraph.h"
#include "pixelpart-runtime/effect/ShaderGraph.h"
#include "pixelpart-runtime/effect/EffectRuntimeContext.h"
#include "pixelpart-runtime/engine/EffectRuntimeQuery.h"
#include "pixelpart-runtime/engine/MultiThreadedEffectEngine.h"
#include "pixelpart-runtime/engine/SingleThreadedEffectEngine.h"
#include "pixelpart-runtime/engine/DefaultParticleGenerator.h"
#include "pixelpart-runtime/engine/DefaultParticleModifier.h"
#include "pixelpart-runtime/engine/ParticleCollection.h"
#include "pixelpart-runtime/vertex/VertexFormat.h"
#include "pixelpart-runtime/vertex/VertexAttribute.h"
#include "pixelpart-runtime/json/json.hpp"
#include <cstdint>
#include <cstring>
#include <locale>
#include <exception>
#include <algorithm>

#ifdef PIXELPART_RUNTIME_MULTITHREADING
#include "pixelpart-runtime/platform/StdThreadPool.h"
#endif

namespace pixelpart_unity {
pixelpart::ShaderGraphSpecification shaderGraphSpecificationBiRP = pixelpart::ShaderGraphSpecification();
pixelpart::ShaderGraphSpecification shaderGraphSpecificationURP = pixelpart::ShaderGraphSpecification();
pixelpart::ShaderGraphSpecification shaderGraphSpecificationHDRP = pixelpart::ShaderGraphSpecification();

std::shared_ptr<pixelpart::ThreadPool> threadPool;
std::mt19937 rng;
}

extern "C" {
UNITY_INTERFACE_EXPORT void* UNITY_INTERFACE_API PixelpartLoadEffectResource(const pixelpart_unity::char_t* data, pixelpart_unity::int_t size) {
	if(!data || size <= 0) {
		pixelpart_unity::lastError = pixelpart_unity::invalidArgumentError;
		return nullptr;
	}

	static bool initialized = false;

	if(!initialized) {
		initialized = true;

		try {
			nlohmann::ordered_json jsonShaderGraphSpecification = nlohmann::json::parse(
				PixelpartShaderGraphSpecificationBiRP_json,
				PixelpartShaderGraphSpecificationBiRP_json + PixelpartShaderGraphSpecificationBiRP_json_size);
			nlohmann::ordered_json jsonShaderGraphSpecificationURP = nlohmann::json::parse(
				PixelpartShaderGraphSpecificationURP_json,
				PixelpartShaderGraphSpecificationURP_json + PixelpartShaderGraphSpecificationURP_json_size);
			nlohmann::ordered_json jsonShaderGraphSpecificationHDRP = nlohmann::json::parse(
				PixelpartShaderGraphSpecificationHDRP_json,
				PixelpartShaderGraphSpecificationHDRP_json + PixelpartShaderGraphSpecificationHDRP_json_size);

			pixelpart_unity::shaderGraphSpecificationBiRP = jsonShaderGraphSpecification;
			pixelpart_unity::shaderGraphSpecificationURP = jsonShaderGraphSpecificationURP;
			pixelpart_unity::shaderGraphSpecificationHDRP = jsonShaderGraphSpecificationHDRP;

			pixelpart::ShaderGraph::specification = pixelpart_unity::shaderGraphSpecificationBiRP;

#ifdef PIXELPART_RUNTIME_MULTITHREADING
			pixelpart_unity::threadPool = std::make_shared<pixelpart::StdThreadPool>(std::thread::hardware_concurrency());
#endif
		}
		catch(const std::exception& e) {
			pixelpart_unity::lastError = std::string(e.what());
			return nullptr;
		}
	}

	try {
		pixelpart_unity::EffectResource* effectResource = new pixelpart_unity::EffectResource();
		effectResource->effectAsset = pixelpart::deserializeEffectAsset(data, static_cast<std::size_t>(size));

		return effectResource;
	}
	catch(const std::exception& e) {
		pixelpart_unity::lastError = std::string(e.what());
	}

	return nullptr;
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartDeleteEffectResource(pixelpart_unity::EffectResource* effectResource) {
	if(!effectResource) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectResourceError;
		return;
	}

	delete effectResource;
}

UNITY_INTERFACE_EXPORT void* UNITY_INTERFACE_API PixelpartCreateEffect(pixelpart_unity::EffectResource* effectResource) {
	if(!effectResource) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectResourceError;
		return nullptr;
	}

	try {
		pixelpart_unity::EffectRuntime* effectRuntime = new pixelpart_unity::EffectRuntime();
		effectRuntime->effectAsset = effectResource->effectAsset;

#ifdef PIXELPART_RUNTIME_MULTITHREADING
		effectRuntime->effectEngine = std::make_unique<pixelpart::MultiThreadedEffectEngine>(effectRuntime->effectAsset.effect(),
			std::make_shared<pixelpart::DefaultParticleGenerator>(),
			std::make_shared<pixelpart::DefaultParticleModifier>(),
			pixelpart_unity::threadPool);
#else
		effectRuntime->effectEngine = std::make_unique<pixelpart::SingleThreadedEffectEngine>(effectRuntime->effectAsset.effect(),
			std::make_shared<pixelpart::DefaultParticleGenerator>(),
			std::make_shared<pixelpart::DefaultParticleModifier>());
#endif

		effectRuntime->effectAsset.effect().applyInputs();

		pixelpart::VertexFormat vertexBasedVertexFormat({
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::index, pixelpart::VertexDataGenerationMode::vertex, pixelpart::VertexDataType::typeInt32, 0, 0, sizeof(int32_t)),
				pixelpart::VertexAttribute(effectRuntime->effectAsset.effect().is3d() ? pixelpart::VertexAttributeUsage::position3d : pixelpart::VertexAttributeUsage::position2d, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 1, 0, sizeof(float) * 3),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::color, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 2, 0, sizeof(float) * 4),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::normal, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 3, 0, sizeof(float) * 3),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::textureCoord, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 4, 0, sizeof(float) * 2),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::velocity3d, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 5, 0, sizeof(float) * 4),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::life, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 6, 0, sizeof(float) * 4),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::id, pixelpart::VertexDataGenerationMode::element, pixelpart::VertexDataType::typeFloat, 6, sizeof(float), sizeof(float) * 4)
			},
			pixelpart::VertexWindingOrder::cw);

		pixelpart::VertexFormat instancingVertexFormat({
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::matrix4x4ColumnMajor, pixelpart::VertexDataGenerationMode::instance, pixelpart::VertexDataType::typeFloat, 0, 0, sizeof(float) * 16),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::color, pixelpart::VertexDataGenerationMode::instance, pixelpart::VertexDataType::typeFloat, 1, 0, sizeof(float) * 4),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::velocity3d, pixelpart::VertexDataGenerationMode::instance, pixelpart::VertexDataType::typeFloat, 2, 0, sizeof(float) * 4),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::life, pixelpart::VertexDataGenerationMode::instance, pixelpart::VertexDataType::typeFloat, 3, 0, sizeof(float)),
				pixelpart::VertexAttribute(pixelpart::VertexAttributeUsage::id, pixelpart::VertexDataGenerationMode::instance, pixelpart::VertexDataType::typeFloat, 4, 0, sizeof(float))
			},
			pixelpart::VertexWindingOrder::cw);

		for(const pixelpart::ParticleEmissionPair& emissionPair : effectRuntime->effectAsset.effect().particleEmissionPairs()) {
			const pixelpart::ParticleType& particleType = effectRuntime->effectAsset.effect().particleTypes().at(emissionPair.typeId);

			pixelpart::VertexFormat vertexFormat;
			switch(particleType.renderer()) {
				case pixelpart::ParticleRendererType::sprite:
				case pixelpart::ParticleRendererType::trail:
					vertexFormat = vertexBasedVertexFormat;
					break;
				case pixelpart::ParticleRendererType::mesh:
					vertexFormat = instancingVertexFormat;
					break;
				default:
					break;
			}

			effectRuntime->vertexGenerators[emissionPair] = std::make_unique<pixelpart::ParticleVertexGenerator>(
				effectRuntime->effectAsset.effect(), emissionPair.emitterId, emissionPair.typeId,
				vertexFormat, pixelpart_unity::threadPool);
			effectRuntime->vertexBufferDimensions[emissionPair] = pixelpart::VertexDataBufferDimensions();
		}

		return effectRuntime;
	}
	catch(const std::exception& e) {
		pixelpart_unity::lastError = std::string(e.what());
	}

	return nullptr;
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartDeleteEffect(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	delete effectRuntime;
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartSetEffectTransform(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::matrix4x4_t transformMatrix, pixelpart_unity::vector3_t scale) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	const pixelpart::matrix4_t coordinateConversionMatrix(
		pixelpart::float4_t(1.0, 0.0, 0.0, 0.0),
		pixelpart::float4_t(0.0, 1.0, 0.0, 0.0),
		pixelpart::float4_t(0.0, 0.0, -1.0, 0.0),
		pixelpart::float4_t(0.0, 0.0, 0.0, 1.0));

	pixelpart::math::Matrix4x4<float> floatTransformMatrix;
	std::memcpy(&floatTransformMatrix[0][0], transformMatrix.data, sizeof(float) * 16);

	effectRuntime->transform = pixelpart::Transform(
		coordinateConversionMatrix *
		pixelpart::matrix4_t(floatTransformMatrix) *
		coordinateConversionMatrix);

	for(pixelpart::Node& node : effectRuntime->effectAsset.effect().sceneGraph()) {
		if(node.parentId()) {
			continue;
		}

		node.position().keyframes({ pixelpart::Curve<pixelpart::float3_t>::Point{ 0.0,
			effectRuntime->transform.position() / pixelpart_unity::fromUnity(scale)
		} });
		node.rotation().keyframes({ pixelpart::Curve<pixelpart::float3_t>::Point{ 0.0,
			effectRuntime->transform.rotation()
		} });
		node.scale().keyframes({ pixelpart::Curve<pixelpart::float3_t>::Point{ 0.0,
			effectRuntime->transform.scale()
		} });
	}
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartSelectEffectLod(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::int_t lod) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	effectRuntime->effectEngine->selectLod(static_cast<std::uint32_t>(std::max(lod, 0)));
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartSelectEffectLodForCamera(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::vector3_t cameraPosition) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	cameraPosition.z = -cameraPosition.z;

	std::uint32_t lod = pixelpart::queryEffectLod(
		effectRuntime->effectAsset.effect(), effectRuntime->effectEngine->context(), pixelpart_unity::fromUnity(cameraPosition));

	effectRuntime->effectEngine->selectLod(lod);
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartAdvanceEffect(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::float_t dt,
	pixelpart_unity::bool_t loop, pixelpart_unity::float_t loopTime, pixelpart_unity::float_t speed,
	pixelpart_unity::float_t timeStep, pixelpart_unity::int_t seed, pixelpart_unity::bool_t randomSeed) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	dt = std::max(dt, 0.0f);
	loopTime = std::max(loopTime, 0.0f);
	speed = std::max(speed, 0.0f);
	timeStep = std::max(timeStep * speed, 0.001f);

	effectRuntime->invokedEventIds.clear();

	effectRuntime->simulationTime += pixelpart_unity::fromUnity(dt) * pixelpart_unity::fromUnity(speed);

	while(effectRuntime->simulationTime > pixelpart_unity::fromUnity(timeStep)) {
		effectRuntime->simulationTime -= pixelpart_unity::fromUnity(timeStep);
		effectRuntime->effectEngine->advance(pixelpart_unity::fromUnity(timeStep));

		for(pixelpart::Id eventId : effectRuntime->effectEngine->context().invokedEvents()) {
			effectRuntime->invokedEventIds.push_back(eventId);
		}

		if(loop && effectRuntime->effectEngine->context().time() > pixelpart_unity::fromUnity(loopTime)) {
			effectRuntime->effectEngine->restart();

			if(!randomSeed) {
				effectRuntime->effectEngine->reseed(
					static_cast<std::uint32_t>(pixelpart_unity::fromUnity(std::max(seed, 0))));
			}
		}
	}
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartRestartEffect(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::bool_t clear) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	if(clear) {
		effectRuntime->effectEngine->clearParticles();
	}

	effectRuntime->effectEngine->restart();
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartReseedEffect(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::int_t seed) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	effectRuntime->effectEngine->reseed(
		static_cast<std::uint32_t>(pixelpart_unity::fromUnity(std::max(seed, 0))));
}

UNITY_INTERFACE_EXPORT pixelpart_unity::float_t UNITY_INTERFACE_API PixelpartGetEffectTime(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return 0.0f;
	}

	return pixelpart_unity::toUnity(effectRuntime->effectEngine->context().time());
}

UNITY_INTERFACE_EXPORT pixelpart_unity::bool_t UNITY_INTERFACE_API PixelpartIsEffectFinished(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return false;
	}

	const pixelpart::Effect& effect = effectRuntime->effectAsset.effect();

	return pixelpart::isEffectSimulationFinished(effect,
		effectRuntime->effectEngine->state(),
		effectRuntime->effectEngine->context());
}

UNITY_INTERFACE_EXPORT pixelpart_unity::bool_t UNITY_INTERFACE_API PixelpartIsEffect3d(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return false;
	}

	return effectRuntime->effectAsset.effect().is3d();
}

UNITY_INTERFACE_EXPORT pixelpart_unity::int_t UNITY_INTERFACE_API PixelpartGetEffectNodeCount(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return 0;
	}

	return static_cast<pixelpart_unity::int_t>(effectRuntime->effectAsset.effect().sceneGraph().count());
}

UNITY_INTERFACE_EXPORT pixelpart_unity::int_t UNITY_INTERFACE_API PixelpartGetEffectParticleTypeCount(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return 0;
	}

	return static_cast<pixelpart_unity::int_t>(effectRuntime->effectAsset.effect().particleTypes().count());
}

UNITY_INTERFACE_EXPORT pixelpart_unity::int_t UNITY_INTERFACE_API PixelpartGetEffectParticleEmissionPairCount(pixelpart_unity::EffectRuntime* effectRuntime) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return 0;
	}

	return static_cast<pixelpart_unity::int_t>(effectRuntime->effectAsset.effect().particleEmissionPairs().size());
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartGetEffectParticleEmissionPairs(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::particleemissionpair_t* emissionPairs) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}

	std::vector<pixelpart::ParticleEmissionPair> emissionPairVector =
		effectRuntime->effectAsset.effect().particleEmissionPairs();

	for(std::size_t index = 0; index < emissionPairVector.size(); index++) {
		emissionPairs[index] = pixelpart_unity::particleemissionpair_t{
			emissionPairVector[index].emitterId.value(),
			emissionPairVector[index].typeId.value()
		};
	}
}

UNITY_INTERFACE_EXPORT pixelpart_unity::uint_t UNITY_INTERFACE_API PixelpartGetEffectParticleCount(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::uint_t particleEmitterId, pixelpart_unity::uint_t particleTypeId) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return 0;
	}

	const pixelpart::ParticleCollection* particleCollection = effectRuntime->effectEngine->state().particleCollection(
		pixelpart::Id(particleEmitterId),
		pixelpart::Id(particleTypeId));

	return particleCollection->count();
}

UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartSpawnParticles(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::uint_t particleEmitterId, pixelpart_unity::uint_t particleTypeId, pixelpart_unity::int_t count) {
	if(!effectRuntime || !effectRuntime->effectEngine) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}
	else if(count <= 0) {
		pixelpart_unity::lastError = pixelpart_unity::invalidArgumentError;
		return;
	}

	effectRuntime->effectEngine->generateParticles(
		static_cast<std::uint32_t>(count),
		pixelpart::Id(particleEmitterId),
		pixelpart::Id(particleTypeId),
		pixelpart::EffectRuntimeContext());
}
}
