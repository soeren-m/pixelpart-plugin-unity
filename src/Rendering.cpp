#include "Common.h"
#include "Error.h"
#include "EffectRuntime.h"
#include "pixelpart-runtime/types/Types.h"
#include "pixelpart-runtime/types/Id.h"
#include "pixelpart-runtime/effect/Transform.h"
#include "pixelpart-runtime/effect/Curve.h"
#include "pixelpart-runtime/effect/ParticleType.h"
#include "pixelpart-runtime/effect/Effect.h"
#include "pixelpart-runtime/effect/ParticleEmissionPair.h"
#include "pixelpart-runtime/effect/EffectRuntimeContext.h"
#include "pixelpart-runtime/engine/ParticleCollection.h"
#include "pixelpart-runtime/vertex/VertexDataBufferCollection.h"
#include "pixelpart-runtime/vertex/SceneContext.h"
#include "pixelpart-runtime/platform/ThreadPool.h"
#include <cstdint>
#include <cstring>
#include <cmath>
#include <utility>
#include <vector>
#include <numeric>
#include <exception>
#include <algorithm>

extern "C" {
UNITY_INTERFACE_EXPORT void UNITY_INTERFACE_API PixelpartConstructParticleGeometry(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::uint_t particleEmitterId, pixelpart_unity::uint_t particleTypeId,
	pixelpart_unity::vector3_t cameraPosition, pixelpart_unity::vector3_t cameraForward, pixelpart_unity::vector3_t cameraRight, pixelpart_unity::vector3_t cameraUp, pixelpart_unity::vector3_t effectScale,
	pixelpart_unity::int_t* bufferSizes) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return;
	}
	else if(!bufferSizes) {
		pixelpart_unity::lastError = pixelpart_unity::invalidArgumentError;
		return;
	}

	try {
		pixelpart::ParticleEmissionPair emissionPair = pixelpart::ParticleEmissionPair(
			pixelpart::id_t(particleEmitterId), pixelpart::id_t(particleTypeId));

		const pixelpart::ParticleCollection* particleCollection = effectRuntime->effectEngine->state().particleCollection(
			emissionPair.emitterId, emissionPair.typeId);
		if(!particleCollection) {
			return;
		}

		cameraPosition.z = -cameraPosition.z;
		cameraForward.z = -cameraForward.z;
		cameraRight.z = -cameraRight.z;
		cameraUp.z = -cameraUp.z;

		pixelpart::EffectRuntimeContext runtimeContext = effectRuntime->effectEngine->context();
		pixelpart::SceneContext sceneContext;
		sceneContext.effectScale = pixelpart_unity::fromUnity(effectScale);
		sceneContext.cameraPosition = pixelpart_unity::fromUnity(cameraPosition);
		sceneContext.cameraForward = pixelpart_unity::fromUnity(cameraForward);
		sceneContext.cameraRight = pixelpart_unity::fromUnity(cameraRight);
		sceneContext.cameraUp = pixelpart_unity::fromUnity(cameraUp);

		auto& vertexGenerator = effectRuntime->vertexGenerators.at(emissionPair);
		pixelpart::VertexDataBufferDimensions bufferDimensions = vertexGenerator->buildGeometry(
			particleCollection->readPtr(),
			particleCollection->count(),
			runtimeContext, sceneContext);

		effectRuntime->vertexBufferDimensions[emissionPair] = bufferDimensions;

		for(std::size_t bufferSize : bufferDimensions) {
			*bufferSizes = static_cast<pixelpart_unity::int_t>(bufferSize);
			bufferSizes++;
		}
	}
	catch(const std::exception& e) {
		pixelpart_unity::lastError = std::string(e.what());
	}
}

UNITY_INTERFACE_EXPORT pixelpart_unity::bool_t UNITY_INTERFACE_API PixelpartGenerateParticleVertexData(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::uint_t particleEmitterId, pixelpart_unity::uint_t particleTypeId,
	pixelpart_unity::vector3_t cameraPosition, pixelpart_unity::vector3_t cameraForward, pixelpart_unity::vector3_t cameraRight, pixelpart_unity::vector3_t cameraUp, pixelpart_unity::vector3_t effectScale,
	pixelpart_unity::int_t* triangles, pixelpart_unity::vector3_t* vertices, pixelpart_unity::color_t* colors, pixelpart_unity::vector3_t* normals, pixelpart_unity::vector2_t* uv0, pixelpart_unity::vector4_t* uv1, pixelpart_unity::vector4_t* uv2) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return false;
	}
	else if(!triangles || !vertices || !colors || !normals || !uv0 || !uv1 || !uv2) {
		pixelpart_unity::lastError = pixelpart_unity::invalidArgumentError;
		return false;
	}

	try {
		pixelpart::ParticleEmissionPair emissionPair = pixelpart::ParticleEmissionPair(
			pixelpart::id_t(particleEmitterId), pixelpart::id_t(particleTypeId));

		const pixelpart::Effect& effect = effectRuntime->effectAsset.effect();

		const pixelpart::ParticleCollection* particleCollection =
			effectRuntime->effectEngine->state().particleCollection(emissionPair.emitterId, emissionPair.typeId);
		if(!particleCollection) {
			return false;
		}

		cameraPosition.z = -cameraPosition.z;
		cameraRight.z = -cameraRight.z;
		cameraUp.z = -cameraUp.z;

		pixelpart::EffectRuntimeContext runtimeContext = effectRuntime->effectEngine->context();
		pixelpart::SceneContext sceneContext;
		sceneContext.effectScale = pixelpart_unity::fromUnity(effectScale);
		sceneContext.cameraPosition = pixelpart_unity::fromUnity(cameraPosition);
		sceneContext.cameraForward = pixelpart_unity::fromUnity(cameraForward);
		sceneContext.cameraRight = pixelpart_unity::fromUnity(cameraRight);
		sceneContext.cameraUp = pixelpart_unity::fromUnity(cameraUp);

		auto& vertexGenerator = effectRuntime->vertexGenerators.at(emissionPair);
		vertexGenerator->generateVertexData(pixelpart::VertexDataBufferCollection({
				reinterpret_cast<unsigned char*>(triangles),
				reinterpret_cast<unsigned char*>(vertices),
				reinterpret_cast<unsigned char*>(colors),
				reinterpret_cast<unsigned char*>(normals),
				reinterpret_cast<unsigned char*>(uv0),
				reinterpret_cast<unsigned char*>(uv1),
				reinterpret_cast<unsigned char*>(uv2)
			}),
			particleCollection->readPtr(),
			particleCollection->count(),
			runtimeContext, sceneContext);

		const pixelpart::VertexDataBufferDimensions bufferDimensions = effectRuntime->vertexBufferDimensions[emissionPair];

		if(!effect.is3d()) {
			const float globalZPosition = static_cast<float>(effectRuntime->transform.position().z);

			for(std::uint32_t i = 0; i < bufferDimensions[1]; i++) {
				vertices[i].z = globalZPosition;
			}
		}

		for(std::uint32_t i = 0; i < bufferDimensions[1]; i++) {
			vertices[i].z = -vertices[i].z;
		}
		for(std::uint32_t i = 0; i < bufferDimensions[1]; i++) {
			normals[i].z = -normals[i].z;
		}

		return true;
	}
	catch(const std::exception& e) {
		pixelpart_unity::lastError = std::string(e.what());
	}

    return false;
}

UNITY_INTERFACE_EXPORT pixelpart_unity::bool_t UNITY_INTERFACE_API PixelpartGenerateParticleInstanceData(pixelpart_unity::EffectRuntime* effectRuntime, pixelpart_unity::uint_t particleEmitterId, pixelpart_unity::uint_t particleTypeId,
	pixelpart_unity::vector3_t cameraPosition, pixelpart_unity::vector3_t cameraForward, pixelpart_unity::vector3_t cameraRight, pixelpart_unity::vector3_t cameraUp, pixelpart_unity::vector3_t effectScale,
	pixelpart_unity::matrix4x4_t* transforms, pixelpart_unity::vector4_t* colors, pixelpart_unity::vector4_t* velocities, pixelpart_unity::float_t* lives, pixelpart_unity::float_t* ids) {
	if(!effectRuntime) {
		pixelpart_unity::lastError = pixelpart_unity::invalidEffectRuntimeError;
		return false;
	}
	else if(!transforms || !colors || !velocities || !lives || !ids) {
		pixelpart_unity::lastError = pixelpart_unity::invalidArgumentError;
		return false;
	}

	const pixelpart::math::matrix4x4<float> coordinateConversionMatrix(
		pixelpart::math::vector4<float>(1.0f, 0.0f, 0.0f, 0.0f),
		pixelpart::math::vector4<float>(0.0f, 1.0f, 0.0f, 0.0f),
		pixelpart::math::vector4<float>(0.0f, 0.0f, -1.0f, 0.0f),
		pixelpart::math::vector4<float>(0.0f, 0.0f, 0.0f, 1.0f));

	try {
		pixelpart::ParticleEmissionPair emissionPair = pixelpart::ParticleEmissionPair(
			pixelpart::id_t(particleEmitterId), pixelpart::id_t(particleTypeId));

		const pixelpart::ParticleCollection* particleCollection =
			effectRuntime->effectEngine->state().particleCollection(emissionPair.emitterId, emissionPair.typeId);
		if(!particleCollection) {
			return false;
		}

		cameraPosition.z = -cameraPosition.z;
		cameraForward.z = -cameraForward.z;
		cameraRight.z = -cameraRight.z;
		cameraUp.z = -cameraUp.z;

		pixelpart::EffectRuntimeContext runtimeContext = effectRuntime->effectEngine->context();
		pixelpart::SceneContext sceneContext;
		sceneContext.effectScale = pixelpart_unity::fromUnity(effectScale);
		sceneContext.cameraPosition = pixelpart_unity::fromUnity(cameraPosition);
		sceneContext.cameraForward = pixelpart_unity::fromUnity(cameraForward);
		sceneContext.cameraRight = pixelpart_unity::fromUnity(cameraRight);
		sceneContext.cameraUp = pixelpart_unity::fromUnity(cameraUp);

		auto& vertexGenerator = effectRuntime->vertexGenerators.at(emissionPair);
		vertexGenerator->generateVertexData(pixelpart::VertexDataBufferCollection({
				reinterpret_cast<unsigned char*>(transforms),
				reinterpret_cast<unsigned char*>(colors),
				reinterpret_cast<unsigned char*>(velocities),
				reinterpret_cast<unsigned char*>(lives),
				reinterpret_cast<unsigned char*>(ids)
			}),
			particleCollection->readPtr(),
			particleCollection->count(),
			runtimeContext, sceneContext);

		const pixelpart::VertexDataBufferDimensions bufferDimensions = effectRuntime->vertexBufferDimensions[emissionPair];

		for(std::uint32_t i = 0; i < bufferDimensions[0]; i++) {
			pixelpart_unity::matrix4x4_t& mat = transforms[i];

			pixelpart::math::matrix4x4<float> matrix(
				pixelpart::math::vector4<float>(mat.data[0], mat.data[1], mat.data[2], mat.data[3]),
				pixelpart::math::vector4<float>(mat.data[4], mat.data[5], mat.data[6], mat.data[7]),
				pixelpart::math::vector4<float>(mat.data[8], mat.data[9], mat.data[10], mat.data[11]),
				pixelpart::math::vector4<float>(mat.data[12], mat.data[13], mat.data[14], mat.data[15]));
			matrix = coordinateConversionMatrix * matrix * coordinateConversionMatrix;

			std::memcpy(mat.data, &matrix.columns[0], sizeof(float) * 16);
		}

		return true;
	}
	catch(const std::exception& e) {
		pixelpart_unity::lastError = std::string(e.what());
	}

	return false;
}
}
