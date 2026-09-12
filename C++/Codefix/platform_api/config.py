from __future__ import annotations

import ipaddress
import os
import re
from dataclasses import dataclass
from pathlib import Path
from urllib.parse import SplitResult, urlsplit


class PlatformConfigError(ValueError):
    """表示平台配置没有满足失败关闭边界。"""


_CORRELATION_PATTERN = re.compile(r"[A-Za-z0-9._:-]{1,128}\Z")


def valid_correlation_id(value: str) -> bool:
    return _CORRELATION_PATTERN.fullmatch(value) is not None


def _parse_loopback_origin(value: str) -> SplitResult:
    parsed = urlsplit(value)
    if (
        parsed.scheme != "http"
        or parsed.username is not None
        or parsed.password is not None
        or not parsed.hostname
        or parsed.path not in ("", "/")
        or parsed.query
        or parsed.fragment
    ):
        raise PlatformConfigError(
            "CODEFIX_PLATFORM_KERNEL_ORIGIN must be a plain loopback HTTP origin"
        )
    try:
        address = ipaddress.ip_address(parsed.hostname)
    except ValueError as error:
        raise PlatformConfigError(
            "CODEFIX_PLATFORM_KERNEL_ORIGIN must use a literal loopback address"
        ) from error
    if not address.is_loopback:
        raise PlatformConfigError(
            "CODEFIX_PLATFORM_KERNEL_ORIGIN must remain on loopback in Stage 79"
        )
    try:
        port = parsed.port
    except ValueError as error:
        raise PlatformConfigError("kernel origin port is invalid") from error
    if port is None or not 1 <= port <= 65535:
        raise PlatformConfigError("kernel origin must declare a valid port")
    return parsed


def _positive_float(environment: str, default: float) -> float:
    raw = os.environ.get(environment)
    if raw is None:
        return default
    try:
        value = float(raw)
    except ValueError as error:
        raise PlatformConfigError(f"{environment} must be numeric") from error
    if not 0.05 <= value <= 60.0:
        raise PlatformConfigError(f"{environment} is outside the allowed range")
    return value


def _positive_int(environment: str, default: int, maximum: int) -> int:
    raw = os.environ.get(environment)
    if raw is None:
        return default
    try:
        value = int(raw)
    except ValueError as error:
        raise PlatformConfigError(f"{environment} must be an integer") from error
    if not 1 <= value <= maximum:
        raise PlatformConfigError(f"{environment} is outside the allowed range")
    return value


@dataclass(frozen=True)
class PlatformConfig:
    kernel_host: str
    kernel_port: int
    internal_service_token: str
    frontend_root: Path
    connect_timeout_seconds: float = 2.0
    read_timeout_seconds: float = 15.0
    max_request_body_bytes: int = 64 * 1024
    max_response_body_bytes: int = 2 * 1024 * 1024

    @classmethod
    def from_environment(cls) -> "PlatformConfig":
        """只从受控环境读取内核地址和服务凭据，避免秘密进入参数或仓库。"""

        parsed = _parse_loopback_origin(
            os.environ.get(
                "CODEFIX_PLATFORM_KERNEL_ORIGIN", "http://127.0.0.1:8765"
            )
        )
        token = os.environ.get("CODEFIX_PLATFORM_INTERNAL_TOKEN", "")
        if not 32 <= len(token) <= 4096 or "\r" in token or "\n" in token:
            raise PlatformConfigError(
                "CODEFIX_PLATFORM_INTERNAL_TOKEN must contain 32-4096 safe bytes"
            )
        configured_frontend_root = Path(
            os.environ.get("CODEFIX_PLATFORM_FRONTEND_ROOT", "frontend")
        )
        if configured_frontend_root.is_symlink():
            raise PlatformConfigError("platform frontend root is unavailable")
        try:
            frontend_root = configured_frontend_root.resolve(strict=True)
        except OSError as error:
            raise PlatformConfigError(
                "platform frontend root is unavailable"
            ) from error
        if not frontend_root.is_dir():
            raise PlatformConfigError("platform frontend root is unavailable")
        return cls(
            kernel_host=parsed.hostname or "",
            kernel_port=parsed.port or 0,
            internal_service_token=token,
            frontend_root=frontend_root,
            connect_timeout_seconds=_positive_float(
                "CODEFIX_PLATFORM_CONNECT_TIMEOUT_SECONDS", 2.0
            ),
            read_timeout_seconds=_positive_float(
                "CODEFIX_PLATFORM_READ_TIMEOUT_SECONDS", 15.0
            ),
            max_request_body_bytes=_positive_int(
                "CODEFIX_PLATFORM_MAX_REQUEST_BODY_BYTES", 64 * 1024, 1024 * 1024
            ),
            max_response_body_bytes=_positive_int(
                "CODEFIX_PLATFORM_MAX_RESPONSE_BODY_BYTES",
                2 * 1024 * 1024,
                8 * 1024 * 1024,
            ),
        )
