import json
import sys
from pathlib import Path
import pytest
from fastapi.testclient import TestClient

BACKEND_DIR = Path(__file__).resolve().parents[1]
if str(BACKEND_DIR) not in sys.path:
    sys.path.insert(0, str(BACKEND_DIR))

import main as backend_main  # noqa: E402

client = TestClient(backend_main.app)


def test_health_endpoint():
    res = client.get("/health")
    assert res.status_code == 200
    body = res.json()
    assert body["status"] == "ok"
    assert body["service"] == "Ombolix AI Router"
    assert body["version"] == "0.3.0"


def test_providers_endpoint_lists_all_and_handles_missing_keys(monkeypatch):
    for var in [
        "GEMINI_API_KEY",
        "ANTHROPIC_API_KEY",
        "DEEPSEEK_API_KEY",
        "OPENAI_API_KEY",
        "OLLAMA_BASE_URL",
    ]:
        monkeypatch.delenv(var, raising=False)

    res = client.get("/api/v1/providers")
    assert res.status_code == 200
    body = res.json()
    assert body["active_default"] == "none"

    providers = {p["id"]: p for p in body["providers"]}
    assert set(providers.keys()) == {"gemini", "claude", "deepseek", "openai", "ollama"}
    assert all(p["configured"] is False for p in providers.values())

    monkeypatch.setenv("GEMINI_API_KEY", "test-only-dummy-key")
    res2 = client.get("/api/v1/providers")
    assert res2.status_code == 200
    body2 = res2.json()
    assert body2["active_default"] == "gemini"
    providers2 = {p["id"]: p for p in body2["providers"]}
    assert providers2["gemini"]["configured"] is True
    assert providers2["claude"]["configured"] is False
    assert providers2["deepseek"]["configured"] is False
    assert providers2["openai"]["configured"] is False
    assert providers2["ollama"]["configured"] is False


@pytest.mark.parametrize(
    "payload",
    [
        {"action": "get_scene_summary", "params": {}, "summary": "Sahne ozeti"},
        {
            "action": "spawn_actor",
            "params": {"type": "PointLight", "label": "Torch01", "location": {"x": 0, "y": 0, "z": 250}},
            "summary": "Isik ekle",
        },
        {
            "action": "transform_selected_actors",
            "params": {"delta_location": {"x": 0, "y": 0, "z": 50}, "scale": {"x": 1.5, "y": 1.5, "z": 1.5}},
            "summary": "Secili aktorleri tasi",
        },
        {
            "action": "set_light_properties",
            "params": {"actor_label": "Torch01", "intensity": 5000, "color": {"r": 1.0, "g": 0.8, "b": 0.6}, "temperature": 3500},
            "summary": "Isik ayarla",
        },
        {
            "action": "rename_selected_actors",
            "params": {"prefix": "ArenaPillar", "start_index": 1},
            "summary": "Yeniden adlandir",
        },
        {
            "action": "duplicate_selected_actors",
            "params": {"offset": {"x": 200, "y": 0, "z": 0}, "count": 5},
            "summary": "Cogalt",
        },
        {
            "action": "organize_scene_outliner",
            "params": {},
            "summary": "Outliner duzenle",
        },
        {
            "action": "fix_overlapping_lights",
            "params": {"max_allowed_overlaps": 2},
            "summary": "Cakisan isiklari optimize et",
        },
    ],
)
def test_extract_proposed_action_valid_six_actions(payload):
    raw = f"Islem hazir.\n<OMBOLIX_ACTION>{json.dumps(payload)}</OMBOLIX_ACTION>"
    clean_reply, action = backend_main.extract_proposed_action(raw)
    assert clean_reply == "Islem hazir."
    assert action is not None
    assert action.action == payload["action"]
    assert action.summary == payload["summary"]


@pytest.mark.parametrize(
    "bad_block",
    [
        "{not-valid-json}",
        json.dumps({}),
        json.dumps({"action": "delete_everything", "params": {}}),
        json.dumps({"action": "spawn_actor", "params": {"type": "UnsupportedActor"}}),
        json.dumps({"action": "duplicate_selected_actors", "params": {"count": 25}}),
        json.dumps({"action": "duplicate_selected_actors", "params": {"count": 0}}),
    ],
)
def test_extract_proposed_action_rejects_invalid_json_or_schema(bad_block):
    raw = f"Aciklama metni.\n<OMBOLIX_ACTION>{bad_block}</OMBOLIX_ACTION>"
    clean_reply, action = backend_main.extract_proposed_action(raw)
    assert clean_reply == "Aciklama metni."
    assert action is None


def test_extract_proposed_action_without_block():
    clean_reply, action = backend_main.extract_proposed_action("Normal sohbet yaniti.")
    assert clean_reply == "Normal sohbet yaniti."
    assert action is None


def test_multimodal_payload_build_and_size_guard():
    gemini = backend_main.PROVIDERS["gemini"]
    payload = gemini.build_payload(
        "sys",
        "Sahneyi incele",
        model="gemini-3.5-flash-lite",
        image_base64="/9j/4AAQSkZJRg==",
        image_mime="image/jpeg",
    )
    assert isinstance(payload["input"], list)
    assert len(payload["input"]) == 2
    assert payload["input"][0]["type"] == "text"
    assert payload["input"][1]["type"] == "image"
    assert payload["input"][1]["mime_type"] == "image/jpeg"

    oversized = "A" * (backend_main.MAX_VIEWPORT_IMAGE_BASE64_LEN + 10)
    res_oversize = client.post(
        "/api/v1/chat",
        json={"prompt": "test", "viewport_image_base64": oversized, "viewport_image_mime": "image/jpeg"},
    )
    assert res_oversize.status_code == 422

    res_bad_mime = client.post(
        "/api/v1/chat",
        json={"prompt": "test", "viewport_image_base64": "AAAA", "viewport_image_mime": "application/pdf"},
    )
    assert res_bad_mime.status_code == 422


def test_budget_endpoint_and_cost_estimation(tmp_path, monkeypatch):
    from budget_guard import BudgetGuard

    guard = BudgetGuard(ledger_path=tmp_path / "ledger.json")
    monkeypatch.setattr(backend_main, "budget_guard", guard)
    monkeypatch.setenv("OMBOLIX_DAILY_BUDGET_USD", "2.5")

    assert guard.estimate_cost_usd("gemini", 4000, 1000) == 0.0
    assert guard.estimate_cost_usd("ollama", 4000, 1000) == 0.0
    assert guard.estimate_cost_usd("claude", 4000, 1000) > 0.0

    guard.record_spend("claude", 0.25)
    res = client.get("/api/v1/budget")
    assert res.status_code == 200
    body = res.json()
    assert body["daily_budget_usd"] == 2.5
    assert body["spent_usd"] == pytest.approx(0.25)
    assert body["remaining_usd"] == pytest.approx(2.25)
    assert body["request_count"] == 1


def test_budget_exceeded_triggers_automatic_free_fallback(tmp_path, monkeypatch):
    from budget_guard import BudgetGuard

    guard = BudgetGuard(ledger_path=tmp_path / "ledger.json")
    monkeypatch.setattr(backend_main, "budget_guard", guard)
    monkeypatch.setenv("OMBOLIX_DAILY_BUDGET_USD", "0.01")
    monkeypatch.setenv("ANTHROPIC_API_KEY", "dummy-paid-key")
    monkeypatch.setenv("GEMINI_API_KEY", "dummy-free-key")
    guard.record_spend("claude", 0.02)

    async def fake_gemini_generate(system_prompt, user_prompt, model_override=None, image_base64=None, image_mime="image/jpeg"):
        return "Ucretsiz Gemini fallback yaniti."

    monkeypatch.setattr(backend_main.PROVIDERS["gemini"], "generate", fake_gemini_generate)

    res = client.post(
        "/api/v1/chat",
        json={"prompt": "Kisa test", "mode": "instant", "preferred_provider": "Claude"},
    )
    assert res.status_code == 200
    body = res.json()
    assert body["fallback_used"] is True
    assert "budget" in (body["fallback_reason"] or "").lower()
    assert "Gemini" in body["model_used"]
    assert body["reply"] == "Ucretsiz Gemini fallback yaniti."
