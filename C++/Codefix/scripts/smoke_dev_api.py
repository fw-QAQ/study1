#!/usr/bin/env python3
"""CodeFix-Agent 开发 API 端到端冒烟脚本。

这个脚本用于第 12 阶段的可复现演示：它会启动开发 API bridge，
再用 HTTP 调用导入、扫描、诊断、报告和测试接口，确认轻量前端所依赖
的后端契约真实可用。
"""

from __future__ import annotations

import argparse
import json
import socket
import subprocess
import sys
import tempfile
import time
import urllib.error
import urllib.request
from pathlib import Path
from typing import Any


class SmokeFailure(RuntimeError):
    """表示演示链路没有达到预期验收条件。"""


def default_repo_root() -> Path:
    """返回项目根目录。

    冒烟脚本通常从仓库根目录运行，但也允许从其他目录启动；用脚本位置
    推导根目录，可以让 README 中的命令更稳定。
    """

    return Path(__file__).resolve().parents[1]


def request_json(method: str, url: str, payload: dict[str, Any] | None = None) -> dict[str, Any]:
    """发送 JSON 请求并返回 JSON 响应。

    这里使用 Python 标准库而不是 requests，是为了让演示脚本不增加新的
    安装步骤；第 12 阶段的重点是可复现，而不是引入额外依赖。
    """

    headers = {}
    body = None
    if payload is not None:
        headers["Content-Type"] = "application/json"
        body = json.dumps(payload).encode("utf-8")

    request = urllib.request.Request(url, data=body, headers=headers, method=method)
    try:
        with urllib.request.urlopen(request, timeout=15) as response:
            response_body = response.read().decode("utf-8")
    except urllib.error.HTTPError as error:
        error_body = error.read().decode("utf-8", errors="replace")
        raise SmokeFailure(f"{method} {url} failed with HTTP {error.code}: {error_body}") from error
    except urllib.error.URLError as error:
        raise SmokeFailure(f"{method} {url} failed: {error}") from error

    try:
        return json.loads(response_body)
    except json.JSONDecodeError as error:
        raise SmokeFailure(f"{method} {url} did not return JSON: {response_body}") from error


def request_text(url: str) -> str:
    """读取纯文本响应。

    诊断报告接口返回 Markdown，不应该为了脚本方便而改变后端契约，所以
    冒烟脚本单独保留文本读取函数。
    """

    try:
        with urllib.request.urlopen(url, timeout=15) as response:
            return response.read().decode("utf-8", errors="replace")
    except urllib.error.HTTPError as error:
        error_body = error.read().decode("utf-8", errors="replace")
        raise SmokeFailure(f"GET {url} failed with HTTP {error.code}: {error_body}") from error
    except urllib.error.URLError as error:
        raise SmokeFailure(f"GET {url} failed: {error}") from error


def assert_condition(condition: bool, message: str) -> None:
    """用统一异常表达验收失败。"""

    if not condition:
        raise SmokeFailure(message)


def start_api_server(args: argparse.Namespace, repo_root: Path) -> subprocess.Popen[str]:
    """启动开发 API bridge。

    冒烟脚本自己启动服务，是为了让演示命令只有一条；如果以后换成正式
    C++ HTTP 服务，也可以把这里替换为新的启动命令。
    """

    if args.server_bin:
        command = [
            str(args.server_bin),
            "--host",
            args.host,
            "--port",
            str(args.port),
            "--max-request-body-bytes",
            str(args.max_request_body_bytes),
            "--workspace-root",
            str(args.workspace_root),
            "--diagnosis-workspace-root",
            str(args.diagnosis_workspace_root),
            "--knowledge-root",
            str(repo_root / "knowledge"),
            "--frontend-root",
            str(repo_root / "frontend"),
        ]
    else:
        command = [
            sys.executable,
            str(repo_root / "scripts" / "dev_api_server.py"),
            "--host",
            args.host,
            "--port",
            str(args.port),
            "--repo-root",
            str(repo_root),
        ]
        if args.workspace_root:
            command.extend(["--workspace-root", str(args.workspace_root)])
        if args.codefix_bin:
            command.extend(["--codefix-bin", str(args.codefix_bin)])

    return subprocess.Popen(
        command,
        cwd=repo_root,
        text=True,
        encoding="utf-8",
        errors="replace",
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
    )


def stop_api_server(process: subprocess.Popen[str] | None) -> str:
    """停止由脚本启动的开发 API bridge。"""

    if process is None:
        return ""

    process.terminate()
    try:
        output, _ = process.communicate(timeout=5)
    except subprocess.TimeoutExpired:
        process.kill()
        output, _ = process.communicate(timeout=5)
        raise SmokeFailure("server did not finish graceful SIGTERM shutdown")
    return output or ""


def free_port() -> int:
    """为自启动 C++ 服务分配临时端口，避免与开发中的 8765 服务冲突。"""

    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as listener:
        listener.bind(("127.0.0.1", 0))
        return int(listener.getsockname()[1])


def verify_request_body_limit(
    api_base: str,
    max_request_body_bytes: int,
) -> None:
    """确认传输层拒绝超限 Body，并保持 JSON 错误响应。"""

    outgoing = urllib.request.Request(
        f"{api_base}/projects/import",
        data=b"x" * (max_request_body_bytes + 1),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    try:
        urllib.request.urlopen(outgoing, timeout=15)
    except urllib.error.HTTPError as error:
        body = error.read().decode("utf-8", errors="replace")
        assert_condition(error.code == 413, "oversized request did not return 413")
        try:
            parsed = json.loads(body)
        except json.JSONDecodeError as decode_error:
            raise SmokeFailure(
                f"oversized request did not return JSON: {body}"
            ) from decode_error
        assert_condition("error" in parsed, "oversized JSON response has no error field")
        return
    raise SmokeFailure("oversized request was unexpectedly accepted")


def wait_for_health(api_base: str, process: subprocess.Popen[str] | None, timeout_seconds: float) -> dict[str, Any]:
    """等待 API bridge 可以响应 health。

    服务启动需要一点时间；这里用轮询而不是固定 sleep，可以让机器快时更快
    完成，机器慢时也有明确超时错误。
    """

    deadline = time.monotonic() + timeout_seconds
    last_error = ""
    while time.monotonic() < deadline:
        if process is not None and process.poll() is not None:
            raise SmokeFailure("dev API server exited before health check completed")
        try:
            return request_json("GET", f"{api_base}/health")
        except SmokeFailure as error:
            last_error = str(error)
            time.sleep(0.25)
    raise SmokeFailure(f"health check timed out: {last_error}")


def run_smoke(args: argparse.Namespace) -> None:
    """执行完整开发 API 演示链路。

    这个函数就是第 12 阶段的自动化验收清单：每一步都对应前端上的一个
    按钮或展示区域，失败时给出明确的接口和字段原因。
    """

    repo_root = args.repo_root.resolve()
    source_path = (args.source_path or repo_root / "sample_project").resolve()
    process: subprocess.Popen[str] | None = None
    server_output = ""

    temporary_workspace = None
    if args.server_bin and not args.workspace_root:
        temporary_workspace = tempfile.TemporaryDirectory(
            prefix="codefix-codebuild-api-")
        temporary_root = Path(temporary_workspace.name)
        args.workspace_root = temporary_root / "projects"
        args.diagnosis_workspace_root = temporary_root / "diagnosis"
    elif args.server_bin and not args.diagnosis_workspace_root:
        args.diagnosis_workspace_root = (
            args.workspace_root.parent / "diagnosis"
        )
    if args.port == 0:
        args.port = free_port()
    api_base = f"http://{args.host}:{args.port}/api"

    try:
        if not args.use_existing:
            process = start_api_server(args, repo_root)

        print("[1/6] checking API health")
        health = wait_for_health(api_base, process, args.timeout_seconds)
        assert_condition(health.get("codefix_bin_exists") is True, "codefix_mvp binary was not found")
        if args.server_bin:
            verify_request_body_limit(
                api_base,
                args.max_request_body_bytes,
            )

        print("[2/6] importing sample project")
        project = request_json(
            "POST",
            f"{api_base}/projects/import",
            {"name": args.project_id, "sourcePath": str(source_path)},
        )
        assert_condition(project.get("id") == args.project_id, "import returned unexpected project id")

        print("[3/6] scanning imported project")
        scan = request_json("POST", f"{api_base}/projects/{args.project_id}/scan")
        assert_condition(scan.get("project_type") == "cmake", "scan did not detect a CMake project")
        assert_condition(int(scan.get("source_files", 0)) >= 1, "scan did not find source files")

        print("[4/6] running diagnosis")
        diagnosis = request_json("POST", f"{api_base}/projects/{args.project_id}/diagnose")
        errors = diagnosis.get("errors") or []
        assert_condition(diagnosis.get("build", {}).get("success") is False, "sample_project should fail to build")
        assert_condition(len(errors) >= 1, "diagnosis did not return compiler errors")
        assert_condition(errors[0].get("error_type") == "syntax_error", "first error should be syntax_error")

        print("[5/6] reading markdown report")
        report = request_text(f"{api_base}/projects/{args.project_id}/report/markdown")
        assert_condition("# CodeFix-Agent MVP Diagnosis Report" in report, "report title was not found")
        assert_condition("## Build Evidence" in report, "report build evidence section was not found")

        print("[6/6] generating and running tests")
        test_flow = request_json("POST", f"{api_base}/projects/{args.project_id}/tests/flow")
        assert_condition(test_flow.get("generation", {}).get("success") is True, "test generation failed")
        assert_condition(test_flow.get("run", {}).get("success") is True, "generated tests did not pass")

        print("SMOKE_OK")
        print(f"project_workspace={project.get('workspace')}")
        print(f"report_path={diagnosis.get('report_path')}")
        print(f"passed_tests={test_flow.get('run', {}).get('passed_tests')}")
    finally:
        try:
            if not args.use_existing:
                server_output = stop_api_server(process)
                if args.print_server_log and server_output:
                    print("\n--- dev api server log ---")
                    print(server_output.rstrip())
        finally:
            if temporary_workspace is not None:
                temporary_workspace.cleanup()


def parse_args() -> argparse.Namespace:
    """解析冒烟脚本参数。"""

    repo_root = default_repo_root()
    parser = argparse.ArgumentParser(description="Run the CodeFix-Agent development API smoke test.")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--repo-root", type=Path, default=repo_root)
    parser.add_argument("--source-path", type=Path)
    parser.add_argument("--project-id", default="demo_smoke")
    parser.add_argument("--workspace-root", type=Path)
    parser.add_argument("--diagnosis-workspace-root", type=Path)
    parser.add_argument("--codefix-bin", type=Path)
    parser.add_argument("--max-request-body-bytes", type=int, default=4096)
    parser.add_argument(
        "--server-bin",
        type=Path,
        help="start this C++ HTTP server instead of the Python development bridge",
    )
    parser.add_argument("--timeout-seconds", type=float, default=10.0)
    parser.add_argument("--use-existing", action="store_true")
    parser.add_argument("--print-server-log", action="store_true")
    return parser.parse_args()


if __name__ == "__main__":
    try:
        run_smoke(parse_args())
    except SmokeFailure as error:
        print(f"SMOKE_FAILED: {error}", file=sys.stderr)
        sys.exit(1)
