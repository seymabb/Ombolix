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
	const int32 SafeCrit = FMath::Max(0, CriticalCount);
	const int32 SafeWarn = FMath::Max(0, WarningCount);
	if (SafeCrit == 0 && SafeWarn == 0)
	{
		return 100;
	}
	const double RawLoad = static_cast<double>(SafeCrit) * 12.0 + static_cast<double>(SafeWarn) * 3.0;
	const double Decayed = 100.0 * FMath::Exp(-RawLoad / 75.0);
	return FMath::Clamp(FMath::RoundToInt(Decayed), 0, 100);
}

int32 FOmbolixBenchmarkTracker::CalculateHealthScoreForFindings(const TArray<FOmbolixAuditFinding>& Findings)
{
	struct FCategoryCounts
	{
		int32 Critical = 0;
		int32 Warning = 0;
	};

	TMap<FString, FCategoryCounts> CountsByCategory;
	for (const FOmbolixAuditFinding& F : Findings)
	{
		if (F.Severity != EOmbolixAuditSeverity::Critical && F.Severity != EOmbolixAuditSeverity::Warning)
		{
			continue;
		}
		const FString CatKey = F.Category.TrimStartAndEnd().IsEmpty() ? TEXT("General") : F.Category.TrimStartAndEnd();
		FCategoryCounts& Counts = CountsByCategory.FindOrAdd(CatKey);
		if (F.Severity == EOmbolixAuditSeverity::Critical)
		{
			++Counts.Critical;
		}
		else
		{
			++Counts.Warning;
		}
	}

	if (CountsByCategory.Num() == 0)
	{
		return 100;
	}

	// Two-regime diminishing-returns exponential decay per category:
	// - First few criticals hit sharply (~8 pts for 1st critical) so small scenes feel real regressions immediately.
	// - Secondary tail scales smoothly across AAA-sized finding counts (e.g. Lyra PC_AAA vs Mobile_VR) without collapsing to 0.
	double TotalEffectivePenalty = 0.0;
	for (const TPair<FString, FCategoryCounts>& Pair : CountsByCategory)
	{
		const double C = static_cast<double>(Pair.Value.Critical);
		const double W = static_cast<double>(Pair.Value.Warning);
		const double CritPenalty = 12.0 * (1.0 - FMath::Exp(-C / 1.5)) + 18.0 * (1.0 - FMath::Exp(-C / 30.0));
		const double WarnPenalty = 15.0 * (1.0 - FMath::Exp(-W / 25.0));
		TotalEffectivePenalty += FMath::Min(static_cast<double>(MaxPenaltyPerCategory), CritPenalty + WarnPenalty);
	}

	const double Score = 100.0 * FMath::Exp(-TotalEffectivePenalty / 75.0);
	return FMath::Clamp(FMath::RoundToInt(Score), 0, 100);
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
