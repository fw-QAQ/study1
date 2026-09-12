from __future__ import annotations

import http.client
import socket
from dataclasses import dataclass
from typing import Mapping

from .config import PlatformConfig


class KernelUnavailable(RuntimeError):
    pass


class KernelTimeout(RuntimeError):
    pass


class KernelContractError(RuntimeError):
    pass


@dataclass(frozen=True)
class KernelResponse:
    status_code: int
    headers: dict[str, str]
    body: bytes


_RESPONSE_HEADERS = {
    "cache-control",
    "content-type",
    "retry-after",
    "www-authenticate",
    "x-accel-buffering",
}


def _safe_header(value: str, maximum: int) -> str:
    if len(value) > maximum or "\r" in value or "\n" in value:
        raise KernelContractError("forwarded header is invalid")
    return value


class KernelClient:
    """对 C++ Internal Control API 执行无重定向、有限体积、有限超时调用。"""

    def __init__(self, config: PlatformConfig) -> None:
        self._config = config

    def request(
        self,
        method: str,
        path: str,
        *,
        caller_headers: Mapping[str, str],
        correlation_id: str,
        body: bytes = b"",
    ) -> KernelResponse:
        if not (
            path == "/internal/v1/agent"
            or path.startswith("/internal/v1/agent/")
        ) or "?" in path or "#" in path:
            raise KernelContractError("internal path is outside the Agent allowlist")
        if len(body) > self._config.max_request_body_bytes:
            raise KernelContractError("request body exceeds the platform limit")

        headers = {
            "Accept": "application/json, text/markdown, text/event-stream",
            "Connection": "close",
            "X-CodeFix-Internal-Token": self._config.internal_service_token,
            "X-Correlation-ID": _safe_header(correlation_id, 128),
        }
        authorization = caller_headers.get("authorization", "")
        if authorization:
            headers["Authorization"] = _safe_header(authorization, 8192)
        last_event_id = caller_headers.get("last-event-id", "")
        if last_event_id:
            headers["Last-Event-ID"] = _safe_header(last_event_id, 256)
        if body:
            headers["Content-Type"] = "application/json"

        connection = http.client.HTTPConnection(
            self._config.kernel_host,
            self._config.kernel_port,
            timeout=self._config.connect_timeout_seconds,
        )
        try:
            connection.request(method, path, body=body or None, headers=headers)
            response = connection.getresponse()
            if connection.sock is not None:
                connection.sock.settimeout(self._config.read_timeout_seconds)
            declared_length = response.getheader("Content-Length")
            if declared_length is not None:
                try:
                    parsed_length = int(declared_length)
                    if parsed_length < 0:
                        raise KernelContractError(
                            "kernel Content-Length is invalid"
                        )
                    if parsed_length > self._config.max_response_body_bytes:
                        raise KernelContractError("kernel response is too large")
                except ValueError as error:
                    raise KernelContractError(
                        "kernel Content-Length is invalid"
                    ) from error
            chunks: list[bytes] = []
            observed = 0
            while True:
                chunk = response.read(64 * 1024)
                if not chunk:
                    break
                observed += len(chunk)
                if observed > self._config.max_response_body_bytes:
                    raise KernelContractError("kernel response is too large")
                chunks.append(chunk)
            returned_headers = {
                name.lower(): value
                for name, value in response.getheaders()
                if name.lower() in _RESPONSE_HEADERS
            }
            return KernelResponse(response.status, returned_headers, b"".join(chunks))
        except (socket.timeout, TimeoutError) as error:
            raise KernelTimeout("kernel request timed out") from error
        except KernelContractError:
            raise
        except (OSError, http.client.HTTPException) as error:
            raise KernelUnavailable("kernel is unavailable") from error
        finally:
            connection.close()
