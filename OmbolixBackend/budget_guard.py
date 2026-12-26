import datetime
import json
import os
from pathlib import Path
from typing import Dict, Optional

PAID_PROVIDERS = {"claude", "deepseek", "openai"}
FREE_PROVIDERS = {"gemini", "ollama"}

# Approximate blended USD per 1,000 tokens (input + output)
PROVIDER_COST_PER_1K_TOKENS_USD: Dict[str, float] = {
    "gemini": 0.0,
    "ollama": 0.0,
    "deepseek": 0.0014,
    "openai": 0.0050,
    "claude": 0.0150,
}


def default_ledger_path() -> Path:
    repo_root = Path(__file__).resolve().parents[1]
    return repo_root / "Saved" / "OmbolixBudget" / "daily_ledger.json"


class BudgetGuard:
    """Tracks daily estimated API spend in a local JSON ledger and guards against budget overruns."""

    def __init__(self, ledger_path: Optional[Path] = None):
        self.ledger_path = ledger_path or default_ledger_path()

    @staticmethod
    def today_key() -> str:
        return datetime.date.today().isoformat()

    @staticmethod
    def get_daily_limit_usd() -> float:
        raw = os.getenv("OMBOLIX_DAILY_BUDGET_USD", "2.0").strip()
        try:
            val = float(raw)
            return max(0.0, val)
        except ValueError:
            return 2.0

    @staticmethod
    def is_paid_provider(provider_id: str) -> bool:
        return (provider_id or "").strip().lower() in PAID_PROVIDERS

    @staticmethod
    def estimate_cost_usd(provider_id: str, input_chars: int, output_chars: int = 800) -> float:
        pid = (provider_id or "").strip().lower()
        rate = PROVIDER_COST_PER_1K_TOKENS_USD.get(pid, 0.0)
        if rate <= 0.0:
            return 0.0
        est_tokens = max(1, (max(0, input_chars) + max(0, output_chars)) // 4)
        return round((est_tokens / 1000.0) * rate, 6)

    def _load_ledger(self) -> Dict:
        today = self.today_key()
        empty = {"date": today, "spent_usd": 0.0, "request_count": 0, "by_provider": {}}
        if not self.ledger_path.exists():
            return empty
        try:
            data = json.loads(self.ledger_path.read_text(encoding="utf-8"))
            if not isinstance(data, dict) or data.get("date") != today:
                return empty

            spent = float(data.get("spent_usd", 0.0))
            req_count = int(data.get("request_count", 0))
            raw_by_prov = data.get("by_provider", {})
            if not isinstance(raw_by_prov, dict):
                raw_by_prov = {}

            clean_by_prov: Dict[str, float] = {}
            for k, v in raw_by_prov.items():
                try:
                    clean_by_prov[str(k)] = max(0.0, float(v))
                except (TypeError, ValueError):
                    continue

            if spent < 0.0 or req_count < 0 or spent != spent:  # NaN check
                return empty

            return {
                "date": today,
                "spent_usd": spent,
                "request_count": req_count,
                "by_provider": clean_by_prov,
            }
        except (OSError, json.JSONDecodeError, TypeError, ValueError):
            return empty

    def _save_ledger(self, data: Dict) -> None:
        self.ledger_path.parent.mkdir(parents=True, exist_ok=True)
        self.ledger_path.write_text(json.dumps(data, indent=2), encoding="utf-8")

    def get_status(self) -> Dict:
        data = self._load_ledger()
        limit = self.get_daily_limit_usd()
        spent = round(float(data.get("spent_usd", 0.0)), 6)
        remaining = round(max(0.0, limit - spent), 6)
        return {
            "date": data.get("date", self.today_key()),
            "daily_budget_usd": limit,
            "spent_usd": spent,
            "remaining_usd": remaining,
            "request_count": int(data.get("request_count", 0)),
            "by_provider": data.get("by_provider", {}),
        }

    def is_within_budget(self, provider_id: str, estimated_cost_usd: float) -> bool:
        if not self.is_paid_provider(provider_id):
            return True
        status = self.get_status()
        return (status["spent_usd"] + max(0.0, estimated_cost_usd)) <= status["daily_budget_usd"]

    def record_spend(self, provider_id: str, cost_usd: float) -> None:
        pid = (provider_id or "unknown").strip().lower()
        data = self._load_ledger()
        safe_cost = max(0.0, float(cost_usd))
        data["spent_usd"] = round(float(data.get("spent_usd", 0.0)) + safe_cost, 6)
        data["request_count"] = int(data.get("request_count", 0)) + 1
        by_prov = data.setdefault("by_provider", {})
        by_prov[pid] = round(float(by_prov.get(pid, 0.0)) + safe_cost, 6)
        self._save_ledger(data)
