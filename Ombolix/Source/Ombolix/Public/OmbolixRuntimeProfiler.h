#pragma once

#include "CoreMinimal.h"

struct FOmbolixFrameSample
{
	float FrameTimeMs = 0.0f;
	float GameThreadMs = 0.0f;
	float RenderThreadMs = 0.0f;
	float GpuTimeMs = 0.0f;
	float Fps = 0.0f;
};

struct FOmbolixProfileSummary
{
	int32 SampleCount = 0;
	float AvgFps = 0.0f;
	float AvgFrameMs = 0.0f;
	float P95FrameMs = 0.0f;
	int32 SpikeCount = 0;
	FString BottleneckType = TEXT("Balanced");
	float TexturePoolMB = 0.0f;
};

class FOmbolixRuntimeProfiler
{
public:
	static constexpr float Target60FpsFrameMs = 16.67f;

	/** Captures a live frame sample from the active Editor/PIE viewport (safe in headless/-NullRHI mode). */
	static FOmbolixFrameSample CaptureCurrentFrameSample();

	/** Deterministically analyzes a sequence of frame samples for AvgFps, P95, >16.67ms spikes, and bottleneck type. */
	static FOmbolixProfileSummary AnalyzeSamples(const TArray<FOmbolixFrameSample>& Samples);

	/** Reads configured r.Streaming.PoolSize (MB) safely. */
	static float GetConfiguredTexturePoolMB();

	/** Serializes a profile summary to compact JSON for AI context and reports. */
	static FString ExportSummaryJson(const FOmbolixProfileSummary& Summary);
};
