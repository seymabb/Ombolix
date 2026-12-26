import base64
import binascii
import json
import re
from typing import Dict, List, Literal, Optional, Tuple
from fastapi import FastAPI, HTTPException
from pydantic import BaseModel, Field, ValidationError, field_validator
from dotenv import load_dotenv

from budget_guard import BudgetGuard
from providers import (
    AnthropicProvider,
    BaseLLMProvider,
    DeepSeekProvider,
    GeminiProvider,
    OllamaProvider,
    OpenAIProvider,
    ProviderStatus,
)

load_dotenv(override=True)

app = FastAPI(title="Ombolix AI Router Backend", version="0.3.0")
budget_guard = BudgetGuard()

PROVIDERS: Dict[str, BaseLLMProvider] = {
    "gemini": GeminiProvider(),
    "claude": AnthropicProvider(),
    "deepseek": DeepSeekProvider(),
    "openai": OpenAIProvider(),
    "ollama": OllamaProvider(),
}

OMBOLIX_SYSTEM_PROMPT = """Sen Ombolix'sin: Omer Bolat tarafindan gelistirilen, hem genel muhakeme/sohbet/hesaplama konularinda Gemini, Claude ve ChatGPT seviyesinde dogal ve zeki konusan, hem de Unreal Engine 5 (C++, Blueprints, GAS, Replication, AssetRegistry, performans optimizasyonu) konusunda kidemli bas mimar seviyesinde uzman bir yapay zeka asistanisin.

Kurallar:
1. Kullanici genel bir soru, matematik/mantik islemi veya fikir sordugunda robotik kaliplara girmeden dogal, akici ve net cevap ver.
2. Kullanici Unreal Engine 5 kodu veya proje analizi istediginde uydurma API yazma; modern UE5 standartlarini (TObjectPtr, Enhanced Input, GAS, Soft Reference, CoreRedirector) kullan.
3. Eger istek icinde [UE_CONTEXT] veya [SCENE_SUMMARY] verisi varsa (ornegin VRAM/Texture/StaticMesh/Blueprint performans denetim JSON raporu veya Hard Reference raporu), dogrudan bu gercek proje bulgularina dayanarak en kritik sorunlari onceliklendir ve somut UE 5.8 cozum adimlari oner.
4. Kullanici UE5 sahnesinde asagidaki desteklenen aksiyonlardan birini acikca isterse, cevabinin en sonuna YALNIZCA tek bir <OMBOLIX_ACTION>...</OMBOLIX_ACTION> blogu icinde gecerli JSON yaz:
   - "get_scene_summary": params {}
   - "spawn_actor": params {"type": "PointLight"|"SpotLight"|"EmptyActor", "label": "AktorAdi", "location": {"x": 0, "y": 0, "z": 250}}
   - "transform_selected_actors": params {"delta_location": {"x": 0, "y": 0, "z": 100}} ve/veya {"scale": {"x": 2, "y": 2, "z": 2}}
   - "set_light_properties": params {"actor_label": "OpsiyonelIsikAdi", "intensity": 5000, "color": {"r": 1.0, "g": 0.8, "b": 0.6}, "temperature": 3500}
   - "rename_selected_actors": params {"prefix": "Torch", "start_index": 1}
   - "duplicate_selected_actors": params {"offset": {"x": 200, "y": 0, "z": 0}, "count": 3} (count guvenlik siniri: 1..20)
   - "organize_scene_outliner": params {} (klasorsuz aktorleri Ombolix/Lighting, Meshes, Gameplay, Volumes klasorlerine duzenler)
   - "fix_overlapping_lights": params {"max_allowed_overlaps": 2} (cakisan golgeli Movable isiklarda en dusuk yaricapli tasan isiklarin CastShadows bayragini kapatir)
   - Ornek:
     <OMBOLIX_ACTION>{"action": "rename_selected_actors", "params": {"prefix": "ArenaPillar", "start_index": 1}, "summary": "Secili aktorleri ArenaPillar_01.. seklinde yeniden adlandir"}</OMBOLIX_ACTION>
   - Sahne aksiyonu gerekmiyorsa <OMBOLIX_ACTION> blogu EKLEME."""

ACTION_BLOCK_RE = re.compile(r"<OMBOLIX_ACTION>(.*?)</OMBOLIX_ACTION>", re.DOTALL)
UNCLOSED_ACTION_RE = re.compile(r"<OMBOLIX_ACTION>.*$", re.DOTALL)
SECRET_REDACT_RE = re.compile(
    r"(AQ\.[A-Za-z0-9._-]{10,}|AIzaSy[A-Za-z0-9_-]{10,}|sk-ant-[A-Za-z0-9_-]{10,}|sk-[A-Za-z0-9_-]{10,})"
)


def sanitize_error_text(text: str) -> str:
    cleaned = SECRET_REDACT_RE.sub("[REDACTED_KEY]", str(text))
    cleaned = re.sub(r"Traceback \(most recent call last\):.*", "[internal error redacted]", cleaned, flags=re.DOTALL)
    return cleaned[:400]


class Vector3Param(BaseModel):
    x: float
    y: float
    z: float


class ColorRGBParam(BaseModel):
    r: float
    g: float
    b: float


class ProposedActionParams(BaseModel):
    type: Optional[Literal["PointLight", "SpotLight", "EmptyActor"]] = None
    label: Optional[str] = None
    location: Optional[Vector3Param] = None
    delta_location: Optional[Vector3Param] = None
    scale: Optional[Vector3Param] = None
    actor_label: Optional[str] = None
    intensity: Optional[float] = None
    color: Optional[ColorRGBParam] = None
    temperature: Optional[float] = None
    prefix: Optional[str] = None
    start_index: Optional[int] = None
    offset: Optional[Vector3Param] = None
    count: Optional[int] = Field(default=None, ge=1, le=20)
    max_allowed_overlaps: Optional[int] = Field(default=None, ge=0, le=10)


class ProposedAction(BaseModel):
    action: Literal[
        "get_scene_summary",
        "spawn_actor",
        "transform_selected_actors",
        "set_light_properties",
        "rename_selected_actors",
        "duplicate_selected_actors",
        "organize_scene_outliner",
        "fix_overlapping_lights",
    ]
    params: ProposedActionParams = Field(default_factory=ProposedActionParams)
    summary: str = ""


class HealthResponse(BaseModel):
    status: str
    service: str
    version: str


class ProvidersResponse(BaseModel):
    active_default: str
    providers: List[ProviderStatus]


class BudgetResponse(BaseModel):
    date: str
    daily_budget_usd: float
    spent_usd: float
    remaining_usd: float
    request_count: int
    by_provider: Dict[str, float]


MAX_VIEWPORT_IMAGE_BASE64_LEN = 2 * 1024 * 1024


class ChatRequest(BaseModel):
    prompt: str
    mode: str = "auto"
    ue_context: Optional[str] = ""
    scene_summary: Optional[str] = ""
    preferred_provider: str = "Auto"
    routing_policy: str = "Auto"
    viewport_image_base64: Optional[str] = Field(default=None, max_length=MAX_VIEWPORT_IMAGE_BASE64_LEN)
    viewport_image_mime: Literal["image/jpeg", "image/png", "image/webp"] = "image/jpeg"

    @field_validator("viewport_image_base64")
    @classmethod
    def validate_viewport_base64(cls, value: Optional[str]) -> Optional[str]:
        if value is None or value == "":
            return None
        compact = "".join(value.split())
        try:
            decoded = base64.b64decode(compact, validate=True)
        except (binascii.Error, ValueError) as exc:
            raise ValueError("viewport_image_base64 gecersiz Base64 verisi iceriyor.") from exc
        if not decoded:
            raise ValueError("viewport_image_base64 bos goruntu verisi iceremez.")
        return compact


class ChatResponse(BaseModel):
    reply: str
    model_used: str
    routed_mode: str
    proposed_action: Optional[ProposedAction] = None
    fallback_used: bool = False
    fallback_reason: Optional[str] = None


def extract_proposed_action(raw_reply: str) -> Tuple[str, Optional[ProposedAction]]:
    match = ACTION_BLOCK_RE.search(raw_reply)
    if match:
        inner = match.group(1).strip()
        clean_reply = ACTION_BLOCK_RE.sub("", raw_reply)
        clean_reply = UNCLOSED_ACTION_RE.sub("", clean_reply).strip()
        try:
            parsed = json.loads(inner)
            action = ProposedAction.model_validate(parsed)
            return clean_reply, action
        except (json.JSONDecodeError, ValidationError):
            return clean_reply, None

    if "<OMBOLIX_ACTION>" in raw_reply:
        clean_reply = UNCLOSED_ACTION_RE.sub("", raw_reply).strip()
        return clean_reply, None

    return raw_reply.strip(), None


def decide_mode(prompt: str, requested_mode: str, ue_context: str, routing_policy: str) -> str:
    policy = (routing_policy or "Auto").strip().lower()
    if policy == "fast":
        return "instant"
    if policy == "coding":
        return "coding"
    if policy == "architecture":
        return "architect"

    if requested_mode != "auto":
        return requested_mode

    lower_p = (prompt + " " + ue_context).lower()
    heavy_keywords = ["gas", "replication", "rpc", "linker", "crash", "pointer", "uclass", "refactor", "c++", "subsystem"]
    pulse_keywords = ["yeni surum", "ue 5.5", "ue 5.6", "hikaye", "diyalog", "npc", "oyun fikri", "senaryo"]
    if any(k in lower_p for k in heavy_keywords):
        return "architect"
    if any(k in lower_p for k in pulse_keywords):
        return "pulse"
    if len(prompt) < 120 and not ue_context:
        return "instant"
    return "standard"


def build_provider_chain(routed_mode: str, preferred_provider: str) -> List[Tuple[str, BaseLLMProvider, Optional[str]]]:
    chain: List[Tuple[str, BaseLLMProvider, Optional[str]]] = []

    pref = (preferred_provider or "Auto").strip().lower()
    if pref != "auto" and pref in PROVIDERS:
        p = PROVIDERS[pref]
        if p.is_configured():
            chain.append((p.display_name, p, p.default_model))

    policy_orders: Dict[str, List[Tuple[str, Optional[str]]]] = {
        "instant": [("gemini", "gemini-3.5-flash-lite"), ("openai", None), ("deepseek", None), ("ollama", None)],
        "coding": [("deepseek", None), ("claude", None), ("openai", None), ("gemini", "gemini-3.5-flash-lite"), ("ollama", None)],
        "architect": [("claude", None), ("gemini", "gemini-4-hydrogen"), ("openai", None), ("gemini", "gemini-3.5-flash-lite")],
        "pulse": [("gemini", "gemini-3.5-flash-lite"), ("openai", None), ("claude", None)],
        "standard": [("gemini", "gemini-4-hydrogen"), ("claude", None), ("openai", None), ("deepseek", None), ("gemini", "gemini-3.5-flash-lite")],
    }

    seen = {(item[1].provider_id, item[2]) for item in chain}
    for pid, model_override in policy_orders.get(routed_mode, policy_orders["standard"]):
        provider = PROVIDERS[pid]
        if not provider.is_configured():
            continue
        effective_model = model_override or provider.default_model
        key = (pid, effective_model)
        if key not in seen:
            seen.add(key)
            label = f"{provider.display_name} ({effective_model})" if model_override else provider.display_name
            chain.append((label, provider, effective_model))

    return chain


@app.get("/health", response_model=HealthResponse)
async def health():
    return HealthResponse(status="ok", service="Ombolix AI Router", version="0.3.0")


@app.get("/api/v1/providers", response_model=ProvidersResponse)
async def list_providers():
    statuses = [p.status() for p in PROVIDERS.values()]
    active_default = next((s.id for s in statuses if s.configured), "none")
    return ProvidersResponse(active_default=active_default, providers=statuses)


@app.get("/api/v1/budget", response_model=BudgetResponse)
async def get_budget():
    return BudgetResponse(**budget_guard.get_status())


@app.post("/api/v1/chat", response_model=ChatResponse)
async def chat(req: ChatRequest):
    combined_context = "\n".join(p for p in [req.ue_context or "", req.scene_summary or ""] if p.strip())
    routed = decide_mode(req.prompt, req.mode, combined_context, req.routing_policy)

    parts = []
    if req.scene_summary and req.scene_summary.strip():
        parts.append(f"[SCENE_SUMMARY]\n{req.scene_summary.strip()}")
    if req.ue_context and req.ue_context.strip():
        parts.append(f"[UE_CONTEXT]\n{req.ue_context.strip()}")
    parts.append(f"[KULLANICI ISTEGI]\n{req.prompt}")
    full_prompt = "\n\n".join(parts) if len(parts) > 1 else req.prompt

    chain = build_provider_chain(routed, req.preferred_provider)
    if not chain:
        raise HTTPException(
            status_code=503,
            detail="Hicbir AI saglayicisi yapilandirilmamis. .env dosyasina en az bir API anahtari ekleyin.",
        )

    errors = []
    fallback_used = False
    fallback_reason: Optional[str] = None

    for idx, (label, provider, model_override) in enumerate(chain):
        est_in_cost = budget_guard.estimate_cost_usd(provider.provider_id, len(OMBOLIX_SYSTEM_PROMPT) + len(full_prompt))
        if not budget_guard.is_within_budget(provider.provider_id, est_in_cost):
            limit_usd = budget_guard.get_daily_limit_usd()
            fallback_used = True
            fallback_reason = f"Daily budget limit (${limit_usd:.2f}) exceeded for {provider.provider_id}; fell back to free provider."
            errors.append(f"{label}: budget limit exceeded")
            continue

        try:
            raw_reply = await provider.generate(
                OMBOLIX_SYSTEM_PROMPT,
                full_prompt,
                model_override,
                image_base64=req.viewport_image_base64,
                image_mime=req.viewport_image_mime,
            )
            actual_cost = budget_guard.estimate_cost_usd(
                provider.provider_id, len(OMBOLIX_SYSTEM_PROMPT) + len(full_prompt), len(raw_reply)
            )
            budget_guard.record_spend(provider.provider_id, actual_cost)
            clean_reply, proposed_action = extract_proposed_action(raw_reply)
            return ChatResponse(
                reply=clean_reply,
                model_used=label,
                routed_mode=routed,
                proposed_action=proposed_action,
                fallback_used=fallback_used,
                fallback_reason=fallback_reason,
            )
        except Exception as e:
            errors.append(f"{label}: {sanitize_error_text(str(e))}")
            if idx == 0:
                fallback_used = True
                fallback_reason = f"{label} error; fell back to next available provider."

    raise HTTPException(
        status_code=503,
        detail="Hicbir AI saglayicisina ulasilamadi. .env dosyasindaki API anahtarlarini kontrol edin. Detaylar: "
        + sanitize_error_text(" | ".join(errors)),
    )
