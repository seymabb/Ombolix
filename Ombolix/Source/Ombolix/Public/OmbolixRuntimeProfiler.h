#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"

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

struct FOmbolixProfileDelta
{
	FOmbolixProfileSummary Before;
	FOmbolixProfileSummary After;
	float FpsDelta = 0.0f;
	float AvgFrameMsDelta = 0.0f;
	float P95FrameMsDelta = 0.0f;
	int32 SpikeDelta = 0;
};

DECLARE_DELEGATE_OneParam(FOnOmbolixProfileComplete, const FOmbolixProfileSummary& /*Summary*/);
DECLARE_DELEGATE_TwoParams(FOnOmbolixProfileProgress, int32 /*Captured*/, int32 /*Total*/);

class FOmbolixRuntimeProfiler
{
public:
	static constexpr float Target60FpsFrameMs = 16.67f;

	/** Captures a live frame sample from the active Editor/PIE viewport (safe in headless/-NullRHI mode). */
	static FOmbolixFrameSample CaptureCurrentFrameSample();

	/** Captures N consecutive frames non-blockingly via FTSTicker on GameThread (e.g. 60 frames Before/After). */
	static FTSTicker::FDelegateHandle CaptureMultiFrameAsync(
		int32 SampleCount,
		FOnOmbolixProfileComplete OnComplete,
		FOnOmbolixProfileProgress OnProgress = FOnOmbolixProfileProgress()
	);

	static void CancelCapture(FTSTicker::FDelegateHandle& InOutHandle);

	/** Deterministically analyzes a sequence of frame samples for AvgFps, P95, >16.67ms spikes, and bottleneck type. */
	static FOmbolixProfileSummary AnalyzeSamples(const TArray<FOmbolixFrameSample>& Samples);

	/** Computes Before/After live profile delta (positive FpsDelta & negative FrameMsDelta = faster). */
	static FOmbolixProfileDelta CompareProfiles(const FOmbolixProfileSummary& Before, const FOmbolixProfileSummary& After);

	/** Reads configured r.Streaming.PoolSize (MB) safely. */
	static float GetConfiguredTexturePoolMB();

	/** Serializes a profile summary to compact JSON for AI context and reports. */
	static FString ExportSummaryJson(const FOmbolixProfileSummary& Summary);
};
