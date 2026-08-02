#!/usr/bin/env python3
"""启动 C++ 服务并验证通用诊断 HTTP API 的重启恢复。"""

from __future__ import annotations

import argparse
import json
import socket
import sqlite3
import subprocess
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path
from typing import Any


class SmokeFailure(RuntimeError):
    """表示真实 HTTP 诊断闭环未满足阶段验收条件。"""


def free_port() -> int:
    """申请一个临时本地端口，降低并行测试与开发服务冲突的概率。"""

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        return int(listener.getsockname()[1])


def request(
    method: str,
    url: str,
    payload: dict[str, Any] | None = None,
    extra_headers: dict[str, str] | None = None,
) -> tuple[int, str, str]:
    """发送 HTTP 请求并同时返回状态码、Content-Type 和正文。"""

    body = None
    headers: dict[str, str] = dict(extra_headers or {})
    if payload is not None:
        body = json.dumps(payload).encode("utf-8")
        headers["Content-Type"] = "application/json"
    outgoing = urllib.request.Request(
        url,
        data=body,
        headers=headers,
        method=method,
    )
    try:
        with urllib.request.urlopen(outgoing, timeout=20) as response:
            return (
                int(response.status),
                response.headers.get("Content-Type", ""),
                response.read().decode("utf-8", errors="replace"),
            )
    except urllib.error.HTTPError as error:
        return (
            int(error.code),
            error.headers.get("Content-Type", ""),
            error.read().decode("utf-8", errors="replace"),
        )


def require(condition: bool, message: str) -> None:
    """把合同断言统一转换成可读的冒烟失败。"""

    if not condition:
        raise SmokeFailure(message)


def wait_for_health(base_url: str, process: subprocess.Popen[str]) -> None:
    """等待服务真正开始监听，并在进程提前退出时返回启动日志。"""

    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        if process.poll() is not None:
            stdout, stderr = process.communicate(timeout=2)
            raise SmokeFailure(
                f"codefix_server exited early\nstdout={stdout}\nstderr={stderr}"
            )
        try:
            status, _, body = request("GET", f"{base_url}/health")
            if status == 200 and '"status": "ok"' in body:
                return
        except urllib.error.URLError:
            pass
        time.sleep(0.1)
    raise SmokeFailure("codefix_server health endpoint did not become ready")


def verify_concurrent_client(port: int, base_url: str) -> None:
    """保持一个慢请求未完成，确认监听循环仍能处理第二个健康请求。"""

    with socket.create_connection(("127.0.0.1", port), timeout=2) as stalled:
        stalled.sendall(b"GET /api/health HTTP/1.1\r\nHost: localhost\r\n")
        started = time.monotonic()
        status, _, body = request("GET", f"{base_url}/health")
        require(status == 200 and '"status": "ok"' in body, "concurrent health failed")
        require(time.monotonic() - started < 2, "slow client blocked the accept loop")


def verify_frontend(base_url: str) -> None:
    """确认正式服务根路径返回工作台及其本地脚本，而不是 health JSON。"""

    origin = base_url.removesuffix("/api")
    status, content_type, body = request("GET", f"{origin}/")
    require(status == 200, "frontend index request failed")
    require(content_type.startswith("text/html"), "frontend index has wrong content type")
    require("CodeFix-Agent 工作台" in body, "frontend index content is missing")
    script_status, script_type, script = request("GET", f"{origin}/app.js")
    require(script_status == 200, "frontend app.js request failed")
    require(script_type.startswith("text/javascript"), "frontend script has wrong content type")
    require("createWorkbenchApp" in script, "frontend application script is missing")


def verify_slow_sse_does_not_block(
    workspace: Path,
    port: int,
    base_url: str,
) -> None:
    """固定一个非终态持久化任务，确认慢 SSE 占用期间健康请求仍能及时完成。"""

    task_id = "http_slow_sse_task"
    status, _, body = request(
        "POST",
        f"{base_url}/diagnosis/tasks",
        {
            "task_id": task_id,
            "domain": "auto",
            "input_text": "Redis memory pressure for SSE concurrency verification",
            "context": {
                "service": "sse-check-service",
                "redis_target": "redis-sse-check",
                "host_target": "host-sse-check",
            },
        },
    )
    require(status == 202, f"slow SSE fixture create failed: {status} {body}")
    wait_for_terminal_task(f"{base_url}/diagnosis/tasks/{task_id}")
    events = json.loads(
        request(
            "GET",
            f"{base_url}/diagnosis/tasks/{task_id}/events",
        )[2]
    )["items"]
    require(events, "slow SSE fixture has no persisted events")
    cursor = events[-1]["event_id"]

    database_path = workspace / "diagnosis" / "diagnosis.sqlite3"
    with sqlite3.connect(database_path, timeout=5) as database:
        original_status, original_payload = database.execute(
            "SELECT status,payload_json FROM diagnosis_tasks WHERE task_id=?",
            (task_id,),
        ).fetchone()
        pending_payload = json.loads(original_payload)
        pending_payload["status"] = "pending"
        database.execute(
            "UPDATE diagnosis_tasks SET status=?,payload_json=? WHERE task_id=?",
            ("pending", json.dumps(pending_payload), task_id),
        )
        database.commit()

    try:
        with socket.create_connection(("127.0.0.1", port), timeout=2) as stalled:
            stalled.sendall(
                (
                    f"GET /api/diagnosis/tasks/{task_id}/events/stream HTTP/1.1\r\n"
                    "Host: localhost\r\n"
                    f"Last-Event-ID: {cursor}\r\n"
                    "Connection: close\r\n\r\n"
                ).encode("ascii")
            )
            started = time.monotonic()
            health_status, _, health_body = request(
                "GET",
                f"{base_url}/health",
            )
            require(
                health_status == 200 and '"status": "ok"' in health_body,
                "health failed while SSE was waiting",
            )
            require(
                time.monotonic() - started < 2,
                "slow SSE blocked a normal health request",
            )

            headers = b""
            while b"\r\n\r\n" not in headers:
                headers += stalled.recv(4096)
            require(b"200 OK" in headers, "slow SSE stream did not open")
            require(
                b"text/event-stream" in headers.lower(),
                "slow SSE stream returned the wrong content type",
            )
    finally:
        with sqlite3.connect(database_path, timeout=5) as database:
            database.execute(
                "UPDATE diagnosis_tasks SET status=?,payload_json=? WHERE task_id=?",
                (original_status, original_payload, task_id),
            )
            database.commit()


def start_server(
    server_bin: Path,
    repo_root: Path,
    workspace: Path,
    port: int,
) -> subprocess.Popen[str]:
    """以固定持久化目录启动一个新的服务进程，供重启前后复用。"""

    process = subprocess.Popen(
        [
            str(server_bin),
            "--host",
            "127.0.0.1",
            "--port",
            str(port),
            "--workspace-root",
            str(workspace / "projects"),
            "--diagnosis-workspace-root",
            str(workspace / "diagnosis"),
            "--knowledge-root",
            str(repo_root / "knowledge"),
        ],
        cwd=repo_root,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )
    wait_for_health(f"http://127.0.0.1:{port}/api", process)
    return process


def stop_server(process: subprocess.Popen[str] | None) -> None:
    """完整等待服务进程退出，确保同一端口可被下一次启动复用。"""

    if process is None or process.poll() is not None:
        return
    process.terminate()
    try:
        process.wait(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        process.wait(timeout=5)
        raise SmokeFailure(
            "server did not finish graceful SIGTERM shutdown"
        )


def wait_for_terminal_task(resource: str) -> dict[str, Any]:
    """轮询异步 Task，直到进入终态或超过真实 HTTP 冒烟期限。"""

    deadline = time.monotonic() + 10
    latest: dict[str, Any] = {}
    while time.monotonic() < deadline:
        status, _, body = request("GET", resource)
        require(status == 200, f"task query failed: {status} {body}")
        latest = json.loads(body)
        if latest.get("status") in {"succeeded", "failed", "cancelled"}:
            return latest
        time.sleep(0.02)
    raise SmokeFailure(f"diagnosis task did not reach a terminal state: {latest}")


def sse_event_ids(body: str) -> list[str]:
    """提取 SSE id 行，用于验证首次重放和 Last-Event-ID 续传。"""

    return [
        line[4:]
        for line in body.splitlines()
        if line.startswith("id: ")
    ]


def collect_sse_events(
    resource: str,
    expected_count: int,
) -> tuple[int, str, str, list[str]]:
    """兼容持续连接和批次重连两种 SSE 传输，按 Last-Event-ID 收集到终态。"""

    deadline = time.monotonic() + 10
    cursor = ""
    bodies: list[str] = []
    event_ids: list[str] = []
    latest_status = 0
    latest_type = ""
    while time.monotonic() < deadline:
        headers = {"Last-Event-ID": cursor} if cursor else None
        latest_status, latest_type, body = request(
            "GET",
            f"{resource}/events/stream",
            extra_headers=headers,
        )
        bodies.append(body)
        new_ids = sse_event_ids(body)
        event_ids.extend(new_ids)
        if new_ids:
            cursor = new_ids[-1]
        if len(event_ids) >= expected_count:
            return (
                latest_status,
                latest_type,
                "".join(bodies),
                event_ids,
            )
    raise SmokeFailure(
        f"SSE did not deliver {expected_count} events: {len(event_ids)}"
    )


def run_smoke(server_bin: Path, repo_root: Path) -> None:
    """提交任务后重启真实服务，再验证全部诊断查询资源。"""

    port = free_port()
    base_url = f"http://127.0.0.1:{port}/api"
    with tempfile.TemporaryDirectory(prefix="codefix-diagnosis-api-") as temp:
        workspace = Path(temp)
        process: subprocess.Popen[str] | None = None
        try:
            process = start_server(server_bin, repo_root, workspace, port)
            verify_frontend(base_url)
            verify_concurrent_client(port, base_url)
            task_id = "http_redis_task"
            status, _, created_body = request(
                "POST",
                f"{base_url}/diagnosis/tasks",
                {
                    "task_id": task_id,
                    "domain": "auto",
                    "input_text": "Redis 内存持续上涨并且 API 5xx 增加",
                    "context": {
                        "service": "checkout-service",
                        "redis_target": "redis-cache-01",
                        "host_target": "redis-host-01",
                    },
                },
            )
            require(status == 202, f"create failed: {status} {created_body}")
            created = json.loads(created_body)
            require(created["task"]["status"] == "pending", "task was not accepted as pending")

            resource = f"{base_url}/diagnosis/tasks/{task_id}"
            stream_status, stream_type, stream_body, event_ids = collect_sse_events(
                resource,
                25,
            )
            require(stream_status == 200, "SSE stream request failed")
            require(stream_type.startswith("text/event-stream"), "wrong SSE content type")
            require(len(event_ids) == 25, "SSE stream did not deliver 25 persisted events")
            require("event: report.ready" in stream_body, "SSE stream missed report.ready")
            task_before_restart = wait_for_terminal_task(resource)
            require(task_before_restart["status"] == "succeeded", "task did not succeed")
            verify_slow_sse_does_not_block(workspace, port, base_url)

            stop_server(process)
            process = None
            process = start_server(server_bin, repo_root, workspace, port)

            task = json.loads(request("GET", resource)[2])
            plan = json.loads(request("GET", f"{resource}/plan")[2])
            knowledge = json.loads(request("GET", f"{resource}/knowledge")[2])
            events = json.loads(request("GET", f"{resource}/events")[2])
            report = json.loads(request("GET", f"{resource}/report")[2])
            markdown_status, markdown_type, markdown = request(
                "GET", f"{resource}/report/markdown"
            )

            require(task["skill_id"] == "redis_oom_diagnosis", "wrong routed Skill")
            require(len(plan["steps"]) == 5, "plan does not contain five steps")
            require(len(knowledge["items"]) > 0, "knowledge references are empty")
            require(len(events["items"]) == 25, "event stream is incomplete")
            require(report["task_id"] == task_id, "report belongs to another task")
            require(markdown_status == 200, "Markdown report query failed")
            require(markdown_type.startswith("text/markdown"), "wrong Markdown content type")
            require("evidence" in markdown.lower(), "Markdown report has no evidence section")

            resumed_status, resumed_type, resumed_body = request(
                "GET",
                f"{resource}/events/stream",
                extra_headers={"Last-Event-ID": event_ids[-2]},
            )
            resumed_ids = sse_event_ids(resumed_body)
            require(resumed_status == 200, "resumed SSE stream failed")
            require(resumed_type.startswith("text/event-stream"), "wrong resumed SSE type")
            require(
                resumed_ids == [event_ids[-1]],
                f"Last-Event-ID resumed unexpected events: {resumed_ids}",
            )

            api_task_id = "http_api_5xx_task"
            api_status, _, api_created_body = request(
                "POST",
                f"{base_url}/diagnosis/tasks",
                {
                    "task_id": api_task_id,
                    "domain": "auto",
                    "input_text": "Order API HTTP 503 and timeout rate increased",
                    "context": {
                        "service": "order-service",
                        "url": "http://order-service.local/api/orders",
                        "host_target": "api-host-01",
                    },
                },
            )
            require(
                api_status == 202,
                f"API 5xx create failed: {api_status} {api_created_body}",
            )
            api_created = json.loads(api_created_body)
            require(
                api_created["task"]["status"] == "pending",
                "API 5xx task was not accepted as pending",
            )

            api_resource = f"{base_url}/diagnosis/tasks/{api_task_id}"
            (
                api_stream_status,
                api_stream_type,
                api_stream_body,
                api_event_ids,
            ) = collect_sse_events(
                api_resource,
                24,
            )
            require(api_stream_status == 200, "API 5xx SSE request failed")
            require(
                api_stream_type.startswith("text/event-stream"),
                "wrong API 5xx SSE content type",
            )
            require(
                len(api_event_ids) == 24,
                "API 5xx SSE did not deliver 24 persisted events: "
                f"{api_event_ids}",
            )
            require(
                "event: report.ready" in api_stream_body,
                "API 5xx SSE missed report.ready",
            )
            api_task = wait_for_terminal_task(api_resource)
            require(api_task["status"] == "succeeded", "API 5xx task did not succeed")

            api_plan = json.loads(request("GET", f"{api_resource}/plan")[2])
            api_knowledge = json.loads(
                request("GET", f"{api_resource}/knowledge")[2]
            )
            api_report = json.loads(request("GET", f"{api_resource}/report")[2])
            api_markdown_status, api_markdown_type, api_markdown = request(
                "GET", f"{api_resource}/report/markdown"
            )
            require(
                api_task["skill_id"] == "api_5xx_diagnosis",
                "API 5xx task routed to the wrong Skill",
            )
            require(len(api_plan["steps"]) == 5, "API 5xx plan is incomplete")
            require(
                len(api_knowledge["items"]) > 0
                and all(
                    item["document_id"].startswith("api_5xx_runbook/")
                    for item in api_knowledge["items"]
                ),
                "API 5xx knowledge escaped its Skill scope",
            )
            require(
                "H-dependency-degradation" in api_report["root_causes"],
                "API 5xx report missed the dependency root cause",
            )
            require(
                len(api_report["evidence_refs"]) == 5,
                "API 5xx report did not cite five evidence records",
            )
            require(api_markdown_status == 200, "API 5xx Markdown query failed")
            require(
                api_markdown_type.startswith("text/markdown"),
                "wrong API 5xx Markdown content type",
            )
            require(
                "H-dependency-degradation" in api_markdown,
                "API 5xx Markdown missed its evidence-backed root cause",
            )

            db_task_id = "http_db_slow_query_task"
            db_status, _, db_created_body = request(
                "POST",
                f"{base_url}/diagnosis/tasks",
                {
                    "task_id": db_task_id,
                    "domain": "auto",
                    "input_text": "MySQL 数据库慢查询、SQL timeout 和锁等待增加",
                    "context": {
                        "database": "orders",
                        "table": "orders",
                        "query_fingerprint": "orders-by-customer-status",
                    },
                },
            )
            require(
                db_status == 202,
                f"DB slow-query create failed: {db_status} {db_created_body}",
            )
            db_created = json.loads(db_created_body)
            require(
                db_created["task"]["status"] == "pending",
                "DB slow-query task was not accepted as pending",
            )

            db_resource = f"{base_url}/diagnosis/tasks/{db_task_id}"
            (
                db_stream_status,
                db_stream_type,
                db_stream_body,
                db_event_ids,
            ) = collect_sse_events(
                db_resource,
                21,
            )
            require(db_stream_status == 200, "DB slow-query SSE request failed")
            require(
                db_stream_type.startswith("text/event-stream"),
                "wrong DB slow-query SSE content type",
            )
            require(
                len(db_event_ids) == 21,
                "DB slow-query SSE did not deliver 21 persisted events: "
                f"{db_event_ids}",
            )
            require(
                "event: report.ready" in db_stream_body,
                "DB slow-query SSE missed report.ready",
            )
            require(
                '"message":"diagnosis task succeeded"' in db_stream_body,
                "DB slow-query SSE closed before the terminal status event",
            )
            db_task = wait_for_terminal_task(db_resource)
            require(
                db_task["status"] == "succeeded",
                "DB slow-query task did not succeed",
            )

            db_plan = json.loads(request("GET", f"{db_resource}/plan")[2])
            db_knowledge = json.loads(
                request("GET", f"{db_resource}/knowledge")[2]
            )
            db_report = json.loads(request("GET", f"{db_resource}/report")[2])
            db_markdown_status, db_markdown_type, db_markdown = request(
                "GET", f"{db_resource}/report/markdown"
            )
            require(
                db_task["skill_id"] == "db_slow_query_diagnosis",
                "DB slow-query task routed to the wrong Skill",
            )
            require(len(db_plan["steps"]) == 4, "DB slow-query plan is incomplete")
            require(
                len(db_knowledge["items"]) > 0
                and all(
                    item["document_id"].startswith("db_slow_query_runbook/")
                    for item in db_knowledge["items"]
                ),
                "DB slow-query knowledge escaped its Skill scope",
            )
            require(
                "H-missing-selective-index" in db_report["root_causes"]
                and "H-lock-contention" in db_report["root_causes"]
                and "H-connection-pool-pressure" not in db_report["root_causes"],
                "DB slow-query report did not distinguish its hypotheses",
            )
            require(
                len(db_report["evidence_refs"]) == 4,
                "DB slow-query report did not cite four evidence records",
            )
            require(db_markdown_status == 200, "DB slow-query Markdown query failed")
            require(
                db_markdown_type.startswith("text/markdown"),
                "wrong DB slow-query Markdown content type",
            )
            require(
                "H-missing-selective-index" in db_markdown
                and "No write SQL, CREATE INDEX" in db_markdown
                and "customer-123" not in db_markdown,
                "DB slow-query Markdown missed evidence or redaction boundary",
            )
        finally:
            stop_server(process)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--server-bin", type=Path, required=True)
    parser.add_argument("--repo-root", type=Path, required=True)
    args = parser.parse_args()

    run_smoke(args.server_bin.resolve(), args.repo_root.resolve())
    print("HTTP_DIAGNOSIS_ASYNC_SSE_OK")
    print("HTTP_API_5XX_ASYNC_SSE_OK")
    print("HTTP_DB_SLOW_QUERY_ASYNC_SSE_OK")
    print("HTTP_DIAGNOSIS_RESTART_OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
