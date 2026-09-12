from __future__ import annotations

import asyncio
import json
import re
import uuid
from pathlib import Path
from typing import Awaitable, Callable

from fastapi import FastAPI, Request
from fastapi.responses import JSONResponse, Response

from .client import (
    KernelClient,
    KernelContractError,
    KernelTimeout,
    KernelUnavailable,
)
from .config import PlatformConfig, valid_correlation_id


_TASK_ID = re.compile(r"[A-Za-z0-9_-]{1,128}\Z")
_RESOURCE_PATHS = {
    "state": "state",
    "plan": "plan",
    "knowledge": "knowledge",
    "tools": "tools",
    "evidence": "evidence",
    "events": "events",
}
_FRONTEND_ASSETS = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/index.html": ("index.html", "text/html; charset=utf-8"),
    "/styles.css": ("styles.css", "text/css; charset=utf-8"),
    "/app.js": ("app.js", "text/javascript; charset=utf-8"),
    "/api.js": ("api.js", "text/javascript; charset=utf-8"),
    "/mock-data.js": ("mock-data.js", "text/javascript; charset=utf-8"),
    "/vendor/vue.global.js": (
        "vendor/vue.global.js",
        "text/javascript; charset=utf-8",
    ),
    "/vendor/markdown-it.min.js": (
        "vendor/markdown-it.min.js",
        "text/javascript; charset=utf-8",
    ),
    "/vendor/markdown-it.umd.min.js.map": (
        "vendor/markdown-it.umd.min.js.map",
        "application/json; charset=utf-8",
    ),
}


def _error(status_code: int, category: str, message: str) -> JSONResponse:
    return JSONResponse(
        status_code=status_code,
        content={"error": message, "category": category},
    )


def _task_id(value: str) -> str:
    if _TASK_ID.fullmatch(value) is None:
        raise KernelContractError("invalid task_id path parameter")
    return value


def _caller_headers(request: Request) -> dict[str, str]:
    return {
        "authorization": request.headers.get("authorization", ""),
        "last-event-id": request.headers.get("last-event-id", ""),
    }


def _kernel_path(suffix: str) -> str:
    return "/internal/v1/agent" + suffix


def create_app(config: PlatformConfig | None = None) -> FastAPI:
    """创建无事实存储的 BFF；所有业务响应仍来自 C++ Agent Kernel。"""

    active_config = config or PlatformConfig.from_environment()
    client = KernelClient(active_config)
    application = FastAPI(
        title="CodeFix-Agent Platform API",
        version="0.1.0-stage79",
        docs_url=None,
        redoc_url=None,
        openapi_url=None,
    )

    @application.middleware("http")
    async def correlation_middleware(
        request: Request,
        call_next: Callable[[Request], Awaitable[Response]],
    ) -> Response:
        supplied = request.headers.get("x-correlation-id", "")
        correlation_id = supplied if valid_correlation_id(supplied) else uuid.uuid4().hex
        request.state.correlation_id = correlation_id
        response = await call_next(request)
        response.headers["X-Correlation-ID"] = correlation_id
        return response

    async def proxy(
        request: Request,
        method: str,
        path: str,
        *,
        body: bytes = b"",
    ) -> Response:
        try:
            result = await asyncio.to_thread(
                client.request,
                method,
                path,
                caller_headers=_caller_headers(request),
                correlation_id=request.state.correlation_id,
                body=body,
            )
        except KernelTimeout:
            return _error(504, "kernel_timeout", "C++ Agent Kernel request timed out")
        except KernelUnavailable:
            return _error(503, "kernel_unavailable", "C++ Agent Kernel is unavailable")
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        return Response(
            content=result.body,
            status_code=result.status_code,
            headers=result.headers,
        )

    @application.get("/api/health")
    async def health() -> JSONResponse:
        return JSONResponse(
            {
                "status": "ok",
                "service": "codefix_platform_api",
                "version": "0.1.0-stage79",
                "kernel_transport": "loopback_http",
                "formal_fact_owner": "cpp_agent_kernel",
            }
        )

    @application.get("/api/agent/skills")
    async def agent_skills(request: Request) -> Response:
        return await proxy(request, "GET", _kernel_path("/skills"))

    @application.post("/api/agent/tasks")
    async def create_agent_task(request: Request) -> Response:
        content_length = request.headers.get("content-length")
        if content_length is not None:
            try:
                declared_length = int(content_length)
                if declared_length < 0:
                    return _error(
                        400, "invalid_content_length", "Content-Length is invalid"
                    )
                if declared_length > active_config.max_request_body_bytes:
                    return _error(413, "request_too_large", "request body is too large")
            except ValueError:
                return _error(400, "invalid_content_length", "Content-Length is invalid")
        content_type = request.headers.get("content-type", "").split(";", 1)[0].strip()
        if content_type != "application/json":
            return _error(415, "unsupported_media_type", "application/json is required")
        chunks: list[bytes] = []
        observed = 0
        async for chunk in request.stream():
            observed += len(chunk)
            if observed > active_config.max_request_body_bytes:
                return _error(413, "request_too_large", "request body is too large")
            chunks.append(chunk)
        body = b"".join(chunks)
        try:
            parsed = json.loads(body)
        except (UnicodeDecodeError, json.JSONDecodeError):
            return _error(400, "invalid_json", "request body must be valid JSON")
        if not isinstance(parsed, dict):
            return _error(400, "invalid_json", "request body must be a JSON object")
        return await proxy(request, "POST", _kernel_path("/tasks"), body=body)

    @application.get("/api/agent/tasks/{task_id}")
    async def get_agent_task(task_id: str, request: Request) -> Response:
        try:
            safe_task_id = _task_id(task_id)
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        return await proxy(request, "GET", _kernel_path(f"/tasks/{safe_task_id}"))

    @application.get("/api/agent/tasks/{task_id}/report/markdown")
    async def get_report_markdown(
        task_id: str,
        request: Request,
        locale: str | None = None,
    ) -> Response:
        try:
            safe_task_id = _task_id(task_id)
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        if locale not in (None, "zh-CN"):
            return _error(400, "unsupported_locale", "only zh-CN is supported")
        suffix = "/zh-CN" if locale == "zh-CN" else ""
        return await proxy(
            request,
            "GET",
            _kernel_path(f"/tasks/{safe_task_id}/report/markdown{suffix}"),
        )

    @application.get("/api/agent/tasks/{task_id}/report/markdown/zh-CN")
    async def get_localized_report_markdown(task_id: str, request: Request) -> Response:
        """为前端提供无歧义的中文派生报告路径，并保持 canonical 报告独立。"""
        try:
            safe_task_id = _task_id(task_id)
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        return await proxy(
            request,
            "GET",
            _kernel_path(f"/tasks/{safe_task_id}/report/markdown/zh-CN"),
        )

    @application.get("/api/agent/tasks/{task_id}/report")
    async def get_report(
        task_id: str,
        request: Request,
        locale: str | None = None,
    ) -> Response:
        try:
            safe_task_id = _task_id(task_id)
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        if locale == "zh-CN":
            return await proxy(
                request,
                "GET",
                _kernel_path(
                    f"/tasks/{safe_task_id}/report/markdown/zh-CN"
                ),
            )
        if locale is not None:
            return _error(400, "unsupported_locale", "only zh-CN is supported")
        return await proxy(
            request,
            "GET",
            _kernel_path(f"/tasks/{safe_task_id}/report"),
        )

    @application.get("/api/agent/tasks/{task_id}/events/stream")
    async def stream_agent_events(task_id: str, request: Request) -> Response:
        try:
            safe_task_id = _task_id(task_id)
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        return await proxy(
            request,
            "GET",
            _kernel_path(f"/tasks/{safe_task_id}/events/stream"),
        )

    @application.get("/api/agent/tasks/{task_id}/{resource}")
    async def get_agent_resource(
        task_id: str,
        resource: str,
        request: Request,
    ) -> Response:
        try:
            safe_task_id = _task_id(task_id)
        except KernelContractError as error:
            return _error(400, "platform_contract_rejected", str(error))
        mapped = _RESOURCE_PATHS.get(resource)
        if mapped is None:
            return _error(404, "not_found", "Agent resource was not found")
        return await proxy(
            request,
            "GET",
            _kernel_path(f"/tasks/{safe_task_id}/{mapped}"),
        )

    async def frontend_asset(request: Request) -> Response:
        item = _FRONTEND_ASSETS.get(request.url.path)
        if item is None:
            return _error(404, "not_found", "resource was not found")
        relative, media_type = item
        try:
            unresolved = active_config.frontend_root / relative
            cursor = active_config.frontend_root
            for component in Path(relative).parts:
                cursor /= component
                if cursor.is_symlink():
                    return _error(404, "not_found", "resource was not found")
            candidate = unresolved.resolve(strict=True)
            candidate.relative_to(active_config.frontend_root)
            size = candidate.stat().st_size
            content = candidate.read_bytes()
        except (OSError, ValueError):
            return _error(404, "not_found", "resource was not found")
        if (
            not candidate.is_file()
            or size > 2 * 1024 * 1024
            or len(content) != size
        ):
            return _error(404, "not_found", "resource was not found")
        return Response(content=content, media_type=media_type)

    for asset_path in _FRONTEND_ASSETS:
        application.add_api_route(
            asset_path,
            frontend_asset,
            methods=["GET"],
            include_in_schema=False,
        )

    return application


app = create_app()
