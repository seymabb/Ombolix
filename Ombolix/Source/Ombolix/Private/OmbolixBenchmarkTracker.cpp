#include "OmbolixBenchmarkTracker.h"
#include "Ombolix.h"
#include "Dom/JsonObject.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

int32 FOmbolixBenchmarkTracker::CalculateHealthScore(int32 CriticalCount, int32 WarningCount)
{
	const int32 RawScore = 100 - (FMath::Max(0, CriticalCount) * 12) - (FMath::Max(0, WarningCount) * 3);
	return FMath::Clamp(RawScore, 0, 100);
}

int32 FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(const TArray<FOmbolixAuditFinding>& Findings)
{
	TMap<FString, int32> PenaltyByCategory;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		int32 Penalty = 0;
		if (F.Severity == EOmbolixAuditSeverity::Critical)
		{
			Penalty = 12;
		}
		else if (F.Severity == EOmbolixAuditSeverity::Warning)
		{
			Penalty = 3;
		}

		if (Penalty > 0)
		{
			const FString CatKey = F.Category.TrimStartAndEnd().IsEmpty() ? TEXT("General") : F.Category.TrimStartAndEnd();
			int32& CatTotal = PenaltyByCategory.FindOrAdd(CatKey);
			CatTotal += Penalty;
		}
	}

	int32 TotalCappedPenalty = 0;
	for (const TPair<FString, int32>& Pair : PenaltyByCategory)
	{
		TotalCappedPenalty += FMath::Min(Pair.Value, MaxPenaltyPerCategory);
	}

	return FMath::Clamp(100 - TotalCappedPenalty, 0, 100);
}

FOmbolixBenchmarkSnapshot FOmbolixBenchmarkTracker::BuildSnapshot(const TArray<FOmbolixAuditFinding>& Findings)
{
	FOmbolixBenchmarkSnapshot Snap;
	Snap.Timestamp = FDateTime::Now().ToString(TEXT("%d.%m.%Y %H:%M:%S"));
	Snap.TotalFindings = Findings.Num();

	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity == EOmbolixAuditSeverity::Critical) { ++Snap.CriticalCount; }
		else if (F.Severity == EOmbolixAuditSeverity::Warning) { ++Snap.WarningCount; }
		else { ++Snap.InfoCount; }
		Snap.EstimatedPotentialSavingsMB += F.EstimatedSavingsMB;
	}

	Snap.HealthScore = CalculateHealthScoreForFindings(Findings);
	return Snap;
}

FOmbolixBenchmarkDelta FOmbolixBenchmarkTracker::CompareSnapshots(
	const FOmbolixBenchmarkSnapshot& Baseline,
	const FOmbolixBenchmarkSnapshot& Current)
{
	FOmbolixBenchmarkDelta Delta;
	Delta.bHasBaseline = true;
	Delta.Baseline = Baseline;
	Delta.Current = Current;
	Delta.ScoreDelta = Current.HealthScore - Baseline.HealthScore;
	Delta.CriticalDelta = Current.CriticalCount - Baseline.CriticalCount;
	Delta.WarningDelta = Current.WarningCount - Baseline.WarningCount;
	Delta.SavedVramMB = Baseline.EstimatedPotentialSavingsMB - Current.EstimatedPotentialSavingsMB;
	return Delta;
}

FString FOmbolixBenchmarkTracker::GetDefaultBaselinePath()
{
	return FPaths::ConvertRelativePathToFull(
		FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("OmbolixReports"), TEXT("baseline.json")));
}

bool FOmbolixBenchmarkTracker::SaveBaseline(const FOmbolixBenchmarkSnapshot& Snapshot, const FString& FilePath)
{
	const FString TargetPath = FilePath.IsEmpty() ? GetDefaultBaselinePath() : FilePath;
	const FString Dir = FPaths::GetPath(TargetPath);
	if (!Dir.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*Dir, true);
	}

	TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("health_score"), Snapshot.HealthScore);
	Root->SetNumberField(TEXT("critical_count"), Snapshot.CriticalCount);
	Root->SetNumberField(TEXT("warning_count"), Snapshot.WarningCount);
	Root->SetNumberField(TEXT("info_count"), Snapshot.InfoCount);
	Root->SetNumberField(TEXT("total_findings"), Snapshot.TotalFindings);
	Root->SetNumberField(TEXT("estimated_potential_savings_mb"), Snapshot.EstimatedPotentialSavingsMB);
	Root->SetStringField(TEXT("timestamp"), Snapshot.Timestamp);

	FString Output;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&Output);
	if (!FJsonSerializer::Serialize(Root, Writer))
	{
		return false;
	}

	const bool bSaved = FFileHelper::SaveStringToFile(Output, *TargetPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	if (bSaved)
	{
		UE_LOG(LogOmbolix, Log, TEXT("Saved Ombolix benchmark baseline (Score=%d/100) to '%s'."), Snapshot.HealthScore, *TargetPath);
	}
	return bSaved;
}

bool FOmbolixBenchmarkTracker::LoadBaseline(FOmbolixBenchmarkSnapshot& OutSnapshot, const FString& FilePath)
{
	const FString TargetPath = FilePath.IsEmpty() ? GetDefaultBaselinePath() : FilePath;
	if (!IFileManager::Get().FileExists(*TargetPath))
	{
		return false;
	}

	FString Content;
	if (!FFileHelper::LoadFileToString(Content, *TargetPath))
	{
		return false;
	}

	TSharedPtr<FJsonObject> Root;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Content);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}

	double Val = 0.0;
	if (Root->TryGetNumberField(TEXT("health_score"), Val)) { OutSnapshot.HealthScore = FMath::RoundToInt(Val); }
	if (Root->TryGetNumberField(TEXT("critical_count"), Val)) { OutSnapshot.CriticalCount = FMath::RoundToInt(Val); }
	if (Root->TryGetNumberField(TEXT("warning_count"), Val)) { OutSnapshot.WarningCount = FMath::RoundToInt(Val); }
	if (Root->TryGetNumberField(TEXT("info_count"), Val)) { OutSnapshot.InfoCount = FMath::RoundToInt(Val); }
	if (Root->TryGetNumberField(TEXT("total_findings"), Val)) { OutSnapshot.TotalFindings = FMath::RoundToInt(Val); }
	if (Root->TryGetNumberField(TEXT("estimated_potential_savings_mb"), Val)) { OutSnapshot.EstimatedPotentialSavingsMB = static_cast<float>(Val); }
	Root->TryGetStringField(TEXT("timestamp"), OutSnapshot.Timestamp);

	return true;
}

FOmbolixBenchmarkDelta FOmbolixBenchmarkTracker::EvaluateAgainstBaseline(
	const TArray<FOmbolixAuditFinding>& Findings,
	bool bSaveBaselineIfMissing,
	const FString& FilePath)
{
	const FOmbolixBenchmarkSnapshot Current = BuildSnapshot(Findings);
	FOmbolixBenchmarkSnapshot Baseline;

	if (LoadBaseline(Baseline, FilePath))
	{
		return CompareSnapshots(Baseline, Current);
	}

	if (bSaveBaselineIfMissing)
	{
		SaveBaseline(Current, FilePath);
	}

	FOmbolixBenchmarkDelta NoBaseline;
	NoBaseline.bHasBaseline = false;
	NoBaseline.Current = Current;
	return NoBaseline;
}
