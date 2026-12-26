#include "OmbolixRuntimeProfiler.h"
#include "Ombolix.h"
#include "Dom/JsonObject.h"
#include "Editor.h"
#include "HAL/IConsoleManager.h"
#include "Misc/App.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UnrealClient.h"

float FOmbolixRuntimeProfiler::GetConfiguredTexturePoolMB()
{
	if (IConsoleVariable* PoolVar = IConsoleManager::Get().FindConsoleVariable(TEXT("r.Streaming.PoolSize")))
	{
		return FMath::Max(0.0f, PoolVar->GetFloat());
	}
	return 0.0f;
}

FOmbolixFrameSample FOmbolixRuntimeProfiler::CaptureCurrentFrameSample()
{
	FOmbolixFrameSample Sample;

	if (!IsInGameThread())
	{
		return Sample;
	}

	bool bReadFromStatUnit = false;
	if (GEditor && FApp::CanEverRender())
	{
		if (FViewport* ActiveViewport = GEditor->GetActiveViewport())
		{
			if (FViewportClient* Client = ActiveViewport->GetClient())
			{
				if (const FStatUnitData* Unit = Client->GetStatUnitData())
				{
					const float FrameMs = (Unit->RawFrameTime > 0.0f) ? Unit->RawFrameTime : Unit->FrameTime;
					if (FrameMs > 0.0f)
					{
						Sample.FrameTimeMs = FrameMs;
						Sample.GameThreadMs = (Unit->RawGameThreadTime > 0.0f) ? Unit->RawGameThreadTime : Unit->GameThreadTime;
						Sample.RenderThreadMs = (Unit->RawRenderThreadTime > 0.0f) ? Unit->RawRenderThreadTime : Unit->RenderThreadTime;
						Sample.GpuTimeMs = (Unit->RawGPUFrameTime[0] > 0.0f) ? Unit->RawGPUFrameTime[0] : Unit->GPUFrameTime[0];
						bReadFromStatUnit = true;
					}
				}
			}
		}
	}

	if (!bReadFromStatUnit)
	{
		const double DeltaSec = FApp::GetDeltaTime();
		if (DeltaSec > 0.0 && FMath::IsFinite(DeltaSec))
		{
			Sample.FrameTimeMs = FMath::Clamp(static_cast<float>(DeltaSec * 1000.0), 0.1f, 1000.0f);
			Sample.GameThreadMs = Sample.FrameTimeMs;
		}
	}

	Sample.Fps = (Sample.FrameTimeMs > 0.001f) ? (1000.0f / Sample.FrameTimeMs) : 0.0f;
	return Sample;
}

FOmbolixProfileSummary FOmbolixRuntimeProfiler::AnalyzeSamples(const TArray<FOmbolixFrameSample>& Samples)
{
	FOmbolixProfileSummary Summary;
	Summary.SampleCount = Samples.Num();
	Summary.TexturePoolMB = GetConfiguredTexturePoolMB();

	if (Samples.Num() == 0)
	{
		Summary.BottleneckType = TEXT("Balanced");
		return Summary;
	}

	TArray<float> SortedFrameMs;
	SortedFrameMs.Reserve(Samples.Num());

	double SumFrameMs = 0.0;
	double SumGameMs = 0.0;
	double SumRenderMs = 0.0;
	double SumGpuMs = 0.0;

	for (const FOmbolixFrameSample& S : Samples)
	{
		const float SafeFrame = FMath::Max(0.0f, S.FrameTimeMs);
		SortedFrameMs.Add(SafeFrame);
		SumFrameMs += SafeFrame;
		SumGameMs += FMath::Max(0.0f, S.GameThreadMs);
		SumRenderMs += FMath::Max(0.0f, S.RenderThreadMs);
		SumGpuMs += FMath::Max(0.0f, S.GpuTimeMs);

		if (SafeFrame > Target60FpsFrameMs)
		{
			++Summary.SpikeCount;
		}
	}

	const double CountD = static_cast<double>(Samples.Num());
	Summary.AvgFrameMs = static_cast<float>(SumFrameMs / CountD);
	Summary.AvgFps = (Summary.AvgFrameMs > 0.001f) ? (1000.0f / Summary.AvgFrameMs) : 0.0f;

	SortedFrameMs.Sort();
	const int32 P95Index = FMath::Clamp(FMath::CeilToInt(SortedFrameMs.Num() * 0.95f) - 1, 0, SortedFrameMs.Num() - 1);
	Summary.P95FrameMs = SortedFrameMs[P95Index];

	const float AvgGame = static_cast<float>(SumGameMs / CountD);
	const float AvgRender = static_cast<float>(SumRenderMs / CountD);
	const float AvgGpu = static_cast<float>(SumGpuMs / CountD);

	// Determine dominant bottleneck when exceeding threshold or clearly dominating by >= 15%
	const float MaxUnit = FMath::Max3(AvgGame, AvgRender, AvgGpu);
	if (MaxUnit <= 0.1f)
	{
		Summary.BottleneckType = TEXT("Balanced");
	}
	else if (AvgGpu >= AvgGame * 1.15f && AvgGpu >= AvgRender * 1.15f)
	{
		Summary.BottleneckType = TEXT("GPU");
	}
	else if (AvgGame >= AvgRender * 1.15f && AvgGame >= AvgGpu * 1.15f)
	{
		Summary.BottleneckType = TEXT("CPU-GameThread");
	}
	else if (AvgRender >= AvgGame * 1.15f && AvgRender >= AvgGpu * 1.15f)
	{
		Summary.BottleneckType = TEXT("CPU-RenderThread");
	}
	else
	{
		Summary.BottleneckType = TEXT("Balanced");
	}

	return Summary;
}

FString FOmbolixRuntimeProfiler::ExportSummaryJson(const FOmbolixProfileSummary& Summary)
{
	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("sample_count"), Summary.SampleCount);
	Root->SetNumberField(TEXT("avg_fps"), Summary.AvgFps);
	Root->SetNumberField(TEXT("avg_frame_ms"), Summary.AvgFrameMs);
	Root->SetNumberField(TEXT("p95_frame_ms"), Summary.P95FrameMs);
	Root->SetNumberField(TEXT("spike_count_over_16_67ms"), Summary.SpikeCount);
	Root->SetStringField(TEXT("bottleneck_type"), Summary.BottleneckType);
	Root->SetNumberField(TEXT("texture_pool_mb"), Summary.TexturePoolMB);

	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	FJsonSerializer::Serialize(Root, Writer);
	return Output;
}
