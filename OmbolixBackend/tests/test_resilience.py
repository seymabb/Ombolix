import json
import sys
from pathlib import Path
import httpx
import pytest
from fastapi.testclient import TestClient

BACKEND_DIR = Path(__file__).resolve().parents[1]
if str(BACKEND_DIR) not in sys.path:
    sys.path.insert(0, str(BACKEND_DIR))

import main as backend_main  # noqa: E402
from budget_guard import BudgetGuard  # noqa: E402

client = TestClient(backend_main.app, raise_server_exceptions=False)


# Scenario 1: Corrupted, empty, or wrong-typed budget ledger JSON on disk
def test_chaos_corrupted_budget_ledger_recovers_safely(tmp_path, monkeypatch):
    ledger_file = tmp_path / "daily_ledger.json"
    guard = BudgetGuard(ledger_path=ledger_file)
    monkeypatch.setattr(backend_main, "budget_guard", guard)

    # 1a. Truncated/broken JSON
    ledger_file.write_text("{broken_json", encoding="utf-8")
    res1 = client.get("/api/v1/budget")
    assert res1.status_code == 200
    assert res1.json()["spent_usd"] == 0.0

    # 1b. Empty file
    ledger_file.write_text("", encoding="utf-8")
    res2 = client.get("/api/v1/budget")
    assert res2.status_code == 200
    assert res2.json()["request_count"] == 0

    # 1c. Valid JSON but wrong root type / corrupt numeric field
    ledger_file.write_text(json.dumps(["not", "a", "dict"]), encoding="utf-8")
    res3 = client.get("/api/v1/budget")
    assert res3.status_code == 200
    assert res3.json()["spent_usd"] == 0.0

    ledger_file.write_text(
        json.dumps({"date": BudgetGuard.today_key(), "spent_usd": "not-a-number", "request_count": "bad", "by_provider": []}),
        encoding="utf-8",
    )
    res4 = client.get("/api/v1/budget")
    assert res4.status_code == 200
    assert res4.json()["spent_usd"] == 0.0

    # Verify recording spend still works cleanly after recovery
    guard.record_spend("claude", 0.15)
    res5 = client.get("/api/v1/budget")
    assert res5.status_code == 200
    assert res5.json()["spent_usd"] == pytest.approx(0.15)
    assert res5.json()["request_count"] == 1


# Scenario 2: Paid provider throws 429 / 500 / Timeout -> automatic fallback to free Gemini without HTTP 500
def test_chaos_paid_provider_failure_falls_back_to_gemini(tmp_path, monkeypatch):
    guard = BudgetGuard(ledger_path=tmp_path / "ledger.json")
    monkeypatch.setattr(backend_main, "budget_guard", guard)
    monkeypatch.setenv("ANTHROPIC_API_KEY", "dummy-claude-key")
    monkeypatch.setenv("GEMINI_API_KEY", "dummy-gemini-key")

    async def working_gemini(*args, **kwargs):
        return "Gemini kurtarma yaniti."

    monkeypatch.setattr(backend_main.PROVIDERS["gemini"], "generate", working_gemini)

    for exc in (
        httpx.TimeoutException("Upstream read timeout"),
        RuntimeError("HTTP 429 Too Many Requests"),
        RuntimeError("HTTP 500 Upstream Server Error"),
    ):
        async def failing_claude(*args, _exc=exc, **kwargs):
            raise _exc

        monkeypatch.setattr(backend_main.PROVIDERS["claude"], "generate", failing_claude)

        res = client.post(
            "/api/v1/chat",
            json={"prompt": "Test", "mode": "instant", "preferred_provider": "Claude"},
        )
        assert res.status_code == 200
        body = res.json()
        assert body["fallback_used"] is True
        assert body["fallback_reason"]
        assert "Gemini" in body["model_used"]
        assert body["reply"] == "Gemini kurtarma yaniti."


# Scenario 3: All configured providers fail -> structured JSON 503 error, zero traceback & zero secret leakage
def test_chaos_all_providers_fail_returns_clean_json_no_traceback(tmp_path, monkeypatch):
    guard = BudgetGuard(ledger_path=tmp_path / "ledger.json")
    monkeypatch.setattr(backend_main, "budget_guard", guard)
    for var in ["ANTHROPIC_API_KEY", "DEEPSEEK_API_KEY", "OPENAI_API_KEY", "OLLAMA_BASE_URL"]:
        monkeypatch.delenv(var, raising=False)
    fake_key = "AIza" + "Sy" + "DummyTestRedactionKey0123456789"
    monkeypatch.setenv("GEMINI_API_KEY", fake_key)

    async def broken_gemini(*args, **kwargs):
        raise RuntimeError(f"Upstream failed with key {fake_key}")

    monkeypatch.setattr(backend_main.PROVIDERS["gemini"], "generate", broken_gemini)

    res = client.post("/api/v1/chat", json={"prompt": "Merhaba", "mode": "instant"})
    assert res.status_code == 503
    body = res.json()
    assert isinstance(body, dict) and "detail" in body
    assert "Traceback" not in body["detail"]
    assert fake_key not in body["detail"]
    assert "[REDACTED_KEY]" in body["detail"]


# Scenario 4: Malformed Base64 or >10MB oversized viewport_image_base64 rejected safely with 400/422
def test_chaos_invalid_or_oversized_viewport_image_rejected():
    res_bad_b64 = client.post(
        "/api/v1/chat",
        json={
            "prompt": "Sahneye bak",
            "viewport_image_base64": "!!!NOT-VALID-BASE64###",
            "viewport_image_mime": "image/jpeg",
        },
    )
    assert res_bad_b64.status_code in (400, 422)

    oversized_10mb = "A" * (10 * 1024 * 1024 + 64)
    res_huge = client.post(
        "/api/v1/chat",
        json={
            "prompt": "Sahneye bak",
            "viewport_image_base64": oversized_10mb,
            "viewport_image_mime": "image/jpeg",
        },
    )
    assert res_huge.status_code in (400, 422)


# Scenario 5: Broken, brace-missing, or truncated <OMBOLIX_ACTION> strips tag and preserves chat reply
def test_chaos_broken_action_tags_recovered_cleanly():
    for raw_reply in (
        "Isik onerisi hazir.\n<OMBOLIX_ACTION>{bozuk_json_eksik_parantez</OMBOLIX_ACTION>",
        "Isik onerisi hazir.\n<OMBOLIX_ACTION>gecersiz metin</OMBOLIX_ACTION>",
        "Isik onerisi hazir.\n<OMBOLIX_ACTION>{\"action\": \"spawn_actor\", \"params\": {",
    ):
        clean_reply, action = backend_main.extract_proposed_action(raw_reply)
        assert action is None
        assert clean_reply == "Isik onerisi hazir."
        assert "<OMBOLIX_ACTION>" not in clean_reply


# Scenario 6: Missing .env / zero API keys -> /health, /api/v1/providers, /api/v1/budget all stay 200 OK
def test_chaos_zero_api_keys_keeps_core_endpoints_healthy(tmp_path, monkeypatch):
    guard = BudgetGuard(ledger_path=tmp_path / "ledger.json")
    monkeypatch.setattr(backend_main, "budget_guard", guard)
    for var in ["GEMINI_API_KEY", "ANTHROPIC_API_KEY", "DEEPSEEK_API_KEY", "OPENAI_API_KEY", "OLLAMA_BASE_URL"]:
        monkeypatch.delenv(var, raising=False)

    assert client.get("/health").status_code == 200
    prov = client.get("/api/v1/providers")
    assert prov.status_code == 200
    assert prov.json()["active_default"] == "none"
    bud = client.get("/api/v1/budget")
    assert bud.status_code == 200
    assert bud.json()["remaining_usd"] >= 0.0
