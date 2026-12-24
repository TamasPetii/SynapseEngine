// Copyright (C) 2026 Tamás Péter
// This file is part of SynapseEngine.
//
// SynapseEngine is free software: you can redistribute it and/or modify
// it under the terms of the GNU Affero General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// SynapseEngine is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Affero General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with SynapseEngine. If not, see <https://www.gnu.org/licenses/>.

#include "Engine.h"
#include "Logger/SynLog.h"
#include "ServiceLocator.h"
#include "Vk/Context.h"

#include "Engine/Scene/SceneNames.h"
#include "Engine/Manager/ResourceManager.h"
#include "Engine/Shader/ShaderManager.h"
#include "Engine/Mesh/Builder/StaticMeshBuilder.h"
#include "Engine/Mesh/Converter/DefaultGpuModelConverter.h"
#include "Engine/Mesh/Converter/DefaultModelCooker.h"
#include "Engine/Mesh/Uploader/DefaultGpuModelUploader.h"

#include "Engine/Mesh/Loader/MeshLoaders.h"
#include "Engine/Mesh/Processor/MeshProcessor/MeshProcessors.h"
#include "Engine/Mesh/Source/MeshSources.h"
#include "Engine/Mesh/Factory/MeshFactory.h"

#include "Engine/Audio/Engine/MiniAudioEngine.h"
#include "Engine/Audio/AudioManager.h"

#include "Engine/Render/RenderManager.h"
#include "Engine/Render/RenderPipeline.h"

#include "Engine/Manager/InputManager.h"
#include "Engine/Logger/LogUtils.h"
#include "Engine/Scene/SceneManager.h"
#include "Engine/Scene/Source/Procedural/TestSceneSource.h"
#include "Engine/Scene/Source/Procedural/MaterialPreviewSceneSource.h"
#include "Engine/Scene/Source/Procedural/ModelPreviewSceneSource.h"
#include "Engine/Scene/Source/File/FileSceneSource.h"
#include "Engine/Scene/Source/Procedural/AnimationPreviewSceneSource.h"
#include "Engine/Scene/Source/Procedural/EmptySceneSource.h"
#include "Engine/Environment/EnvironmentManager.h"

#include "Engine/Render/RendererFactory.h"
#include "Engine/Physics/Jolt/JoltPhysicsEngine.h"
#include "Engine/Physics/Box3D/Box3DPhysicsEngine.h"

#include "Engine/Profiler/DefaultGpuProfiler.h"
#include "Engine/Profiler/DefaultCpuProfiler.h"
#include "Engine/Memory/DefaultMemoryProfiler.h"
#include "Engine/Memory/Collectors/SystemMemoryCollector.h"
#include "Engine/Memory/Collectors/VulkanMemoryCollector.h"
#include "Engine/Memory/Collectors/EcsMemoryCollector.h"
#include "Engine/Memory/Collectors/ResourceMemoryCollector.h"
#include "Engine/Memory/Collectors/SceneMemoryCollector.h"
#include "Engine/Statistics/DefaultRenderStatCollector.h"
#include "Engine/Statistics/FrameStatisticsManager.h"

#include "Engine/Serialization/Serializer.h"
#include "Engine/Serialization/Archive/DefaultArchiveRegistry.h"
#include "Engine/Serialization/Archive/Output/Json/NlohmannJsonOutputArchive.h"
#include "Engine/Serialization/Archive/Input/Json/NlohmannJsonInputArchive.h"
#include "Engine/Serialization/Archive/Input/Binary/BinaryInputArchive.h"
#include "Engine/Serialization/Archive/Output/Binary/BinaryOutputArchive.h"
#include "Engine/Serialization/Archive/Input/Xml/TinyXmlInputArchive.h"
#include "Engine/Serialization/Archive/Output/Xml/TinyXmlOutputArchive.h"
#include "Engine/Serialization/Archive/Input/Yaml/YamlCppInputArchive.h"
#include "Engine/Serialization/Archive/Output/Yaml/YamlCppOutputArchive.h"
#include "Engine/Serialization/Archive/Input/Toml/PlusPlusTomlInputArchive.h"
#include "Engine/Serialization/Archive/Output/Toml/PlusPlusTomlOutputArchive.h"
#include "Engine/Scene/Writer/ManifestSceneWriter.h"
#include "Engine/Scene/Loader/ManifestSceneLoader.h"

#include "Engine/Vk/Descriptor/DescriptorUtils.h"
#include "Engine/Video/VideoManager.h"
#include "Engine/Manager/DescriptorManager.h"

#include <print>
#include <filesystem>

namespace Syn
{
	Engine::Engine(const EngineInitParams& params)
	{
		srand(time(0));
		Init(params);
	}

	Engine::~Engine()
	{
		Shutdown();
	}

	void Engine::Update(float deltaTime)
	{
		_frameContext.deltaTime = deltaTime;
		uint32_t currentFrame = _frameContext.currentFrameIndex;

		ServiceLocator::Get<ICpuProfiler>()->BeginFrame(currentFrame);

		//Gpu Uploader Update
		ServiceLocator::Get<Vk::GpuUploader>()->ProcessUploads();

		//Updates
		ServiceLocator::Get<DescriptorManager>()->Update();
		ServiceLocator::Get<ShaderManager>()->Update();
		ServiceLocator::Get<AnimationManager>()->Update();
		ServiceLocator::Get<ModelManager>()->Update();
		ServiceLocator::Get<MaterialManager>()->Update();
		ServiceLocator::Get<ImageManager>()->Update();
		ServiceLocator::Get<AudioManager>()->Update();
		ServiceLocator::Get<VideoManager>()->Update();
		ServiceLocator::Get<EnvironmentManager>()->Update();

		//Notifications
		ServiceLocator::Get<MaterialManager>()->ProcessPendingNotifications();
		ServiceLocator::Get<ModelManager>()->ProcessPendingNotifications();

		_sceneManager->Update(_frameContext.deltaTime, currentFrame);
	
		ServiceLocator::Get<InputManager>()->UpdatePrevious();
	}

	void Engine::Render()
	{
		if (_isMinimized)
			return;

		uint32_t currentFrame = _frameContext.currentFrameIndex;

		_renderManager->WaitForFrame(currentFrame);

		if (_onGuiFlushCallback)
			_onGuiFlushCallback(currentFrame);

		_sceneManager->UpdateGPU(currentFrame);

		_renderManager->RenderFrame(currentFrame, _frameContext.framesInFlight, _sceneManager->GetActiveScene());

		_sceneManager->Finish();

		ServiceLocator::Get<ICpuProfiler>()->ResolveFrame(currentFrame);
		ServiceLocator::Get<PreviewManager>()->FlushCompletedResources();

		AdvanceFrameIndex();
	}

	void Engine::Init(const EngineInitParams& params)
	{
		_onGuiFlushCallback = params.onGuiFlushCallback;

		_inputManager = std::make_unique<InputManager>();
		ServiceLocator::Provide<InputManager>(_inputManager.get());

		InitFrameContext(1);
		InitLogger();
		InitVulkan(params);
		InitTaskExecutor();
		InitSerializer();
		InitResourceManager();
		InitAudioEngine();
		InitRenderManager(params);
		InitSceneManager();
		InitPhysicsEngine();
		InitProfilers();
	}

	void Engine::InitLogger()
	{
		_memorySink = std::make_shared<Syn::MemorySink>();
		Logger::Get().AddSink(_memorySink);
		Logger::Get().AddSink(std::make_shared<Syn::ConsoleSink>());
		Logger::Get().AddSink(std::make_shared<Syn::FileSink>());
	}

	void Engine::InitVulkan(const EngineInitParams& params)
	{
		Vk::ContextInitParams vkContextParams{
			.enableValidation = EnableValidation,
			.getSurfaceExtensionsCallback = params.getSurfaceExtensionsCallback,
			.createSurfaceCallback = params.createSurfaceCallback,
			.getWindowExtentCallback = [=]() -> VkExtent2D {
				auto [width, height] = params.getWindowExtentCallback();
				return VkExtent2D{ width, height };
			}
		};

		_vkContext = std::make_unique<Vk::Context>(vkContextParams);
		ServiceLocator::Provide<Vk::Context>(_vkContext.get());
		_vkContext->InitSwapChain(vkContextParams);

		_gpuUploader = std::make_unique<Vk::GpuUploader>();
		ServiceLocator::Provide<Vk::GpuUploader>(_gpuUploader.get());
	}

	void Engine::InitResourceManager()
	{
		_resourceManager = std::make_unique<ResourceManager>(_frameContext.framesInFlight);
		ServiceLocator::Provide<ResourceManager>(_resourceManager.get());
	}

	void Engine::InitFrameContext(uint32_t framesInFlight) {
		_frameContext.framesInFlight = framesInFlight;
		_frameContext.currentFrameIndex = 0;
		ServiceLocator::Provide<FrameContext>(&_frameContext);
	}

	void Engine::AdvanceFrameIndex() {
		_frameContext.currentFrameIndex = (_frameContext.currentFrameIndex + 1) % _frameContext.framesInFlight;

		static auto lastTime = std::chrono::high_resolution_clock::now();
		static uint32_t frameCount = 0;

		auto currentTime = std::chrono::high_resolution_clock::now();
		frameCount++;

		auto cpuProfiler = ServiceLocator::Get<ICpuProfiler>();
		auto gpuProfiler = ServiceLocator::Get<IGpuProfiler>();

		const bool cpuCaptureDone = cpuProfiler && cpuProfiler->GetHistory().ConsumeCaptureCompletedFlag();
		const bool gpuCaptureDone = gpuProfiler && gpuProfiler->GetHistory().ConsumeCaptureCompletedFlag();
		const float timeDiff = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - lastTime).count();

		if (cpuCaptureDone || gpuCaptureDone || timeDiff >= 1.0f) {
			std::string logReport;

			if (cpuProfiler) {
				logReport += cpuProfiler->GenerateStatsReport("CPU") + "\n";
			}

			if (gpuProfiler) {
				logReport += gpuProfiler->GenerateStatsReport("GPU") + "\n";
			}

			if (!logReport.empty()) {
				std::println("{}", logReport);
			}

			if (timeDiff >= 1.0f && frameCount > 0) {
				const float avgFps = static_cast<float>(frameCount) / timeDiff;
				std::println("FPS: {:.1f} ({:.3f} ms/frame)\n", avgFps, 1000.0f / avgFps);
				frameCount = 0;
				lastTime = currentTime;
			}
		}
	}

	void Engine::InitProfilers()
	{
		float timestampPeriod = _vkContext->GetPhysicalDevice()->GetProperties().limits.timestampPeriod;
		_gpuProfiler = std::make_unique<DefaultGpuProfiler>(_frameContext.framesInFlight, timestampPeriod);
		ServiceLocator::Provide<IGpuProfiler>(_gpuProfiler.get());

		_cpuProfiler = std::make_unique<DefaultCpuProfiler>(_frameContext.framesInFlight);
		ServiceLocator::Provide<ICpuProfiler>(_cpuProfiler.get());

		_renderStatCollector = std::make_unique<DefaultRenderStatCollector>(_frameContext.framesInFlight);
		ServiceLocator::Provide<IRenderStatCollector>(_renderStatCollector.get());

		_frameStatisticsManager = std::make_unique<FrameStatisticsManager>(_frameContext.framesInFlight);
		ServiceLocator::Provide<FrameStatisticsManager>(_frameStatisticsManager.get());

		auto memoryProfiler = std::make_unique<DefaultMemoryProfiler>();
		memoryProfiler->AddCollector(std::make_unique<SystemMemoryCollector>());
		memoryProfiler->AddCollector(std::make_unique<VulkanMemoryCollector>());
		memoryProfiler->AddCollector(std::make_unique<EcsMemoryCollector>());
		memoryProfiler->AddCollector(std::make_unique<ResourceMemoryCollector>());
		memoryProfiler->AddCollector(std::make_unique<SceneMemoryCollector>(_renderManager->GetRenderTargetManager()));
		_memoryProfiler = std::move(memoryProfiler);
		ServiceLocator::Provide<IMemoryProfiler>(_memoryProfiler.get());
	}

	void Engine::InitRenderManager(const EngineInitParams& params)
	{
		_renderManager = std::move(RendererFactory::CreateSceneRenderer(_frameContext.framesInFlight));
		_renderManager->SetGuiRenderCallback(params.onRenderGuiCallback);

		_renderManager->SetPreRenderCallback([](VkCommandBuffer cmd, uint32_t frameIndex, Scene* scene) {
			auto gpuProfiler = ServiceLocator::Get<IGpuProfiler>();
			auto renderStatCollector = ServiceLocator::Get<IRenderStatCollector>();
			auto frameStatManager = ServiceLocator::Get<FrameStatisticsManager>();

			gpuProfiler->ResolveFrame(frameIndex);
			renderStatCollector->ResolveFrame(frameIndex);
			frameStatManager->ResolveFrame(scene, frameIndex, renderStatCollector->GetStats(frameIndex));
			frameStatManager->BeginFrame(cmd, frameIndex);
			gpuProfiler->BeginFrame(cmd, frameIndex);
			renderStatCollector->BeginFrame(cmd, frameIndex);
			});

		_renderManager->SetPostRenderCallback([](VkCommandBuffer cmd, uint32_t frameIndex, Scene* scene) {
			auto frameStatManager = ServiceLocator::Get<FrameStatisticsManager>();
			frameStatManager->EndFrame(cmd, scene, frameIndex);
			});
	}

	void Engine::InitAudioEngine()
	{
		_audioEngine = std::make_unique<MiniAudioEngine>();
		_audioEngine->Init();

		ServiceLocator::Provide<IAudioEngine>(_audioEngine.get());
	}

	void Engine::Shutdown() 
	{
		_vkContext->GetDevice()->WaitIdle();

		_memoryProfiler.reset();
		ServiceLocator::Provide<IMemoryProfiler>(nullptr);

		_sceneManager.reset();
		_renderManager.reset();
		_inputManager.reset();
		_gpuProfiler.reset();
		_cpuProfiler.reset();
		_renderStatCollector.reset();
		_frameStatisticsManager.reset();

		if (_audioEngine) {
			_audioEngine->Shutdown();
			_audioEngine.reset();
			ServiceLocator::Provide<IAudioEngine>(nullptr);
		}

		_resourceManager.reset();
		_gpuUploader.reset();
		_taskExecutor.reset();
		_serializer.reset();
		Vk::DescriptorUtils::Cleanup();
		_vkContext.reset(); //This has to be the last one!
	}

	void Engine::WindowResizeEvent(uint32_t width, uint32_t height) {
		if (width == 0 || height == 0) {
			_isMinimized = true;
			return;
		}

		_isMinimized = false;
		_vkContext->GetSwapChain()->MarkDirty();

#ifdef SYN_PERFORMANCE
		_renderManager->OnResize(width, height);
#endif
	}

	void Engine::InitTaskExecutor()
	{
		size_t hardwareThreads = std::thread::hardware_concurrency();
		size_t workerThreads = std::max<size_t>(1, hardwareThreads - 1);

		_taskExecutor = std::make_unique<tf::Executor>(workerThreads);

		ServiceLocator::Provide<tf::Executor>(_taskExecutor.get());
	}

	void Engine::OnChar(unsigned int codepoint)
	{
		if (!_inputEnabled) return;
	}

	void Engine::OnKey(int key, int scancode, int action, int mods)
	{
		if (!_inputEnabled) return;

		if (action == InputAction::PRESS) {
			_inputManager->SetKeyboardKey(key, true);
		}
		else if (action == InputAction::RELEASE) {
			_inputManager->SetKeyboardKey(key, false);
		}
	}

	void Engine::OnMouseButton(int button, int action, int mods)
	{
		if (!_inputEnabled) return;

		if (action == InputAction::PRESS)
		{
			_inputManager->SetMouseButton(button, true);
		}
		else if (action == InputAction::RELEASE)
		{
			_inputManager->SetMouseButton(button, false);
		}
	}

	void Engine::OnMouseMove(float x, float y)
	{
		if (!_inputEnabled) return;
		_inputManager->SetMousePosition(x, y);
	}

	void Engine::OnScroll(float xOffset, float yOffset)
	{
		//if (!_inputEnabled) return;
		//_inputManager->SetScrollOffset(xOffset, yOffset);
	}

	void Engine::InitSceneManager()
	{
		uint32_t frames = _frameContext.framesInFlight;

		auto writer = std::make_unique<ManifestSceneWriter>();
		auto loader = std::make_unique<ManifestSceneLoader>();

		_sceneManager = std::make_unique<Syn::SceneManager>(std::move(writer), std::move(loader));
		ServiceLocator::Provide<SceneManager>(_sceneManager.get());

		_sceneManager->RegisterScene(SceneNames::Main, [frames]() {
			return std::make_unique<Scene>(frames, std::make_unique<TestSceneSource>());
			});

		_sceneManager->RegisterScene(SceneNames::MaterialPreview, [frames]() {
			return std::make_unique<Scene>(frames, std::make_unique<MaterialPreviewSceneSource>());
			});

		_sceneManager->RegisterScene(SceneNames::ModelPreview, [frames]() {
			return std::make_unique<Scene>(frames, std::make_unique<ModelPreviewSceneSource>());
			});

		_sceneManager->RegisterScene(SceneNames::AnimationPreview, [frames]() {
			return std::make_unique<Scene>(frames, std::make_unique<AnimationPreviewSceneSource>());
			});

		_sceneManager->RegisterScene(SceneNames::Empty, [frames]() {
			return std::make_unique<Scene>(frames, std::make_unique<EmptySceneSource>());
			});

		_sceneManager->LoadScene(SceneNames::Main);
	}

	void Engine::InitPhysicsEngine()
	{
		ServiceLocator::Provide<PhysicsFactory>([]() {
			auto physicsEngine = std::make_unique<JoltPhysicsEngine>();
			//auto physicsEngine = std::make_unique<Box3DPhysicsEngine>();
			physicsEngine->Init();

			return physicsEngine;
			});
	}

	void Engine::InitSerializer()
	{
		auto registry = std::make_unique<DefaultArchiveRegistry>();
		registry->RegisterOutputAuto<NlohmannJsonOutputArchive>(10);
		registry->RegisterInputAuto<NlohmannJsonInputArchive>(10);
		registry->RegisterOutputAuto<BinaryOutputArchive>(10);
		registry->RegisterInputAuto<BinaryInputArchive>(10);
		registry->RegisterOutputAuto<TinyXmlOutputArchive>(10);
		registry->RegisterInputAuto<TinyXmlInputArchive>(10);
		registry->RegisterOutputAuto<YamlCppOutputArchive>(10);
		registry->RegisterInputAuto<YamlCppInputArchive>(10);
		registry->RegisterOutputAuto<PlusPlusTomlOutputArchive>(10);
		registry->RegisterInputAuto<PlusPlusTomlInputArchive>(10);

		auto service = std::make_unique<DefaultSerializationService>(std::move(registry));

		_serializer = std::make_unique<Serializer>(std::move(service));

		ServiceLocator::Provide<Serializer>(_serializer.get());
	}

	AudioManager* Engine::GetAudioManager() {
		return ServiceLocator::Get<AudioManager>();
	}

	MaterialManager* Engine::GetMaterialManager() {
		return ServiceLocator::Get<MaterialManager>();
	}

	ImageManager* Engine::GetImageManager() {
		return ServiceLocator::Get<ImageManager>();
	}

	ModelManager* Engine::GetModelManager() {
		return ServiceLocator::Get<ModelManager>();
	}

	AnimationManager* Engine::GetAnimationManager() {
		return ServiceLocator::Get<AnimationManager>();
	}

	PreviewManager* Engine::GetPreviewManager()
	{
		return ServiceLocator::Get<PreviewManager>();
	}

	VideoManager* Engine::GetVideoManager()
	{
		return ServiceLocator::Get<VideoManager>();
	}

	EnvironmentManager* Engine::GetEnvironmentManager() {
		return ServiceLocator::Get<EnvironmentManager>();
	}
}