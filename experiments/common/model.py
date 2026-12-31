"""Fixed local model transport for experiments; no platform or environment config."""

import json
import re
from http.client import HTTPConnection, HTTPException
from time import perf_counter


class ModelError(RuntimeError):
    pass


class Ollama:
    def __init__(self, name: str):
        self.name = name
        self.options = {"temperature": 0, "seed": 42, "num_ctx": 8192, "num_predict": 1024}
        self.model_digest = self._digest()
        self.info = {"model": name, "digest": self.model_digest, "options": self.options,
                     "ollama_version": self._request("GET", "/api/version").get("version")}

    @staticmethod
    def _request(method, path, body=None):
        conn = HTTPConnection("127.0.0.1", 11434, timeout=180)
        try:
            payload = json.dumps(body, ensure_ascii=False).encode() if body is not None else None
            conn.request(method, path, payload, {"Content-Type": "application/json"})
            response = conn.getresponse()
            if response.status != 200:
                raise ModelError(f"Local Ollama returned HTTP {response.status}")
            raw = response.read(2_000_001)
            if len(raw) > 2_000_000:
                raise ModelError("Ollama response exceeds size limit")
            result = json.loads(raw)
            if not isinstance(result, dict) or "error" in result:
                raise ModelError("Invalid Ollama response")
            return result
        except (OSError, HTTPException, ValueError) as exc:
            raise ModelError(f"Local Ollama request failed: {type(exc).__name__}") from exc
        finally:
            conn.close()

    def _digest(self):
        models = self._request("GET", "/api/tags").get("models", [])
        matches = [m for m in models if isinstance(m, dict) and m.get("name") == self.name]
        if len(matches) != 1 or ":cloud" in self.name or "-cloud" in self.name:
            raise ModelError("Requested model must already exist locally (include its tag)")
        entry = matches[0]
        details = entry.get("details") or {}
        if entry.get("remote_model") or entry.get("remote_host") or details.get("format") == "cloud":
            raise ModelError("Cloud-backed models cannot be used in this experiment")
        digest = str(entry.get("digest", "")).removeprefix("sha256:")
        if not re.fullmatch(r"[0-9a-f]{64}", digest) or not isinstance(entry.get("size"), int) or entry["size"] <= 0:
            raise ModelError("Expected a local model with a recorded digest and nonzero size")
        return digest

    def assert_unchanged(self):
        if self._digest() != self.model_digest:
            raise ModelError("Local model changed during the run")

    def chat(self, system, payload, schema):
        start = perf_counter()
        content = json.dumps(payload, ensure_ascii=False)
        try:
            response = self._request("POST", "/api/chat", {
                "model": self.name, "stream": False, "format": schema, "options": self.options,
                "truncate": False, "shift": False,
                "messages": [{"role": "system", "content": system}, {"role": "user", "content": content}],
            })
        except ModelError as exc:
            return {"status": "transport_error", "error": str(exc), "attempted_calls": 1,
                    "seconds": perf_counter() - start, "input_tokens": None, "output_tokens": None}
        text = response.get("message", {}).get("content") if isinstance(response.get("message"), dict) else None
        reason = response.get("done_reason")
        record = {"seconds": perf_counter() - start, "attempted_calls": 1, "done_reason": reason,
                  "prompt_chars": len(system) + len(content), "raw_output": text if isinstance(text, str) else None}
        for metric, key in (("input_tokens", "prompt_eval_count"), ("output_tokens", "eval_count")):
            value = response.get(key)
            record[metric] = value if type(value) is int and value >= 0 else None
        if response.get("model") != self.name or response.get("done") is not True:
            return {**record, "status": "transport_error"}
        if reason != "stop":
            return {**record, "status": "incomplete"}
        try:
            return {**record, "status": "ok", "value": json.loads(text)}
        except (TypeError, ValueError):
            return {**record, "status": "invalid_output"}


def object_schema(**properties):
    return {"type": "object", "properties": properties, "required": list(properties), "additionalProperties": False}


def array_schema(items, limit):
    return {"type": "array", "items": items, "maxItems": limit}


def string_schema(*values):
    return {"type": "string", **({"enum": list(values)} if values else {})}
