#include "OmbolixHttpClient.h"
#include "Ombolix.h"
#include "OmbolixSettings.h"
#include "Async/Async.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"

void FOmbolixHttpClient::SendChatRequest(
	const FString& UserPrompt,
	const FString& Mode,
	const FString& ProjectContext,
	const FString& SceneSummary,
	FOnOmbolixResponse OnComplete,
	const FString& ViewportImageBase64)
{
	const UOmbolixSettings* Settings = GetDefault<UOmbolixSettings>();
	const FString EndpointUrl = Settings ? Settings->GetChatEndpointUrl() : TEXT("http://127.0.0.1:8000/api/v1/chat");
	const float TimeoutSeconds = Settings ? FMath::Clamp(Settings->RequestTimeoutSeconds, 5.0f, 300.0f) : 60.0f;

	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetURL(EndpointUrl);
	Request->SetVerb(TEXT("POST"));
	Request->SetHeader(TEXT("Content-Type"), TEXT("application/json"));
	Request->SetTimeout(TimeoutSeconds);

	TSharedRef<FJsonObject> Payload = MakeShared<FJsonObject>();
	Payload->SetStringField(TEXT("prompt"), UserPrompt);
	Payload->SetStringField(TEXT("mode"), Mode);
	Payload->SetStringField(TEXT("ue_context"), ProjectContext);
	Payload->SetStringField(TEXT("scene_summary"), SceneSummary);
	Payload->SetStringField(TEXT("preferred_provider"), Settings ? Settings->GetPreferredProviderString() : TEXT("Auto"));
	Payload->SetStringField(TEXT("routing_policy"), Settings ? Settings->GetRoutingPolicyString() : TEXT("Auto"));
	if (!ViewportImageBase64.IsEmpty())
	{
		Payload->SetStringField(TEXT("viewport_image_base64"), ViewportImageBase64);
		Payload->SetStringField(TEXT("viewport_image_mime"), TEXT("image/jpeg"));
	}

	FString BodyString;
	TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&BodyString);
	FJsonSerializer::Serialize(Payload, Writer);
	Request->SetContentAsString(BodyString);

	Request->OnProcessRequestComplete().BindLambda(
		[OnComplete, EndpointUrl](FHttpRequestPtr Req, FHttpResponsePtr Res, bool bConnected)
		{
			auto DispatchResult = [OnComplete](FString Reply, FString Model, bool bSuccess, FString ProposedActionJson)
			{
				if (IsInGameThread())
				{
					OnComplete.ExecuteIfBound(Reply, Model, bSuccess, ProposedActionJson);
				}
				else
				{
					AsyncTask(ENamedThreads::GameThread,
						[OnComplete, Reply = MoveTemp(Reply), Model = MoveTemp(Model), bSuccess, ProposedActionJson = MoveTemp(ProposedActionJson)]()
						{
							OnComplete.ExecuteIfBound(Reply, Model, bSuccess, ProposedActionJson);
						});
				}
			};

			if (!bConnected || !Res.IsValid())
			{
				UE_LOG(LogOmbolix, Warning, TEXT("HTTP connection failed for Ombolix chat request (%s)."), *EndpointUrl);
				const FString ErrMsg = FString::Printf(TEXT("Backend sunucusuna baglanilamadi (%s). Lokal FastAPI sunucusunun calistigindan emin olun."), *EndpointUrl);
				DispatchResult(ErrMsg, TEXT("Offline"), false, FString());
				return;
			}

			if (Res->GetResponseCode() != 200)
			{
				UE_LOG(LogOmbolix, Warning, TEXT("Ombolix backend returned HTTP %d."), Res->GetResponseCode());
				const FString ErrMsg = FString::Printf(TEXT("Sunucu hatasi (%d): %s"), Res->GetResponseCode(), *Res->GetContentAsString());
				DispatchResult(ErrMsg, TEXT("Error"), false, FString());
				return;
			}

			TSharedPtr<FJsonObject> JsonObj;
			TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Res->GetContentAsString());
			if (FJsonSerializer::Deserialize(Reader, JsonObj) && JsonObj.IsValid())
			{
				FString Reply;
				FString Model;
				const bool bHasReply = JsonObj->TryGetStringField(TEXT("reply"), Reply);
				if (!JsonObj->TryGetStringField(TEXT("model_used"), Model))
				{
					Model = TEXT("Unknown");
				}
				if (!bHasReply)
				{
					UE_LOG(LogOmbolix, Warning, TEXT("Ombolix backend JSON response missing 'reply' field."));
					DispatchResult(TEXT("Sunucu yanitinda 'reply' alani bulunamadi."), TEXT("SchemaError"), false, FString());
					return;
				}

				FString ProposedActionJson;
				const TSharedPtr<FJsonObject>* ProposedObj = nullptr;
				if (JsonObj->TryGetObjectField(TEXT("proposed_action"), ProposedObj) && ProposedObj && ProposedObj->IsValid())
				{
					TSharedRef<TJsonWriter<>> ActionWriter = TJsonWriterFactory<>::Create(&ProposedActionJson);
					FJsonSerializer::Serialize(ProposedObj->ToSharedRef(), ActionWriter);
				}

				DispatchResult(MoveTemp(Reply), MoveTemp(Model), true, MoveTemp(ProposedActionJson));
			}
			else
			{
				UE_LOG(LogOmbolix, Warning, TEXT("Failed to deserialize Ombolix backend JSON response."));
				DispatchResult(TEXT("Sunucudan gelen JSON yaniti okunamadi."), TEXT("ParseError"), false, FString());
			}
		}
	);

	Request->ProcessRequest();
}
