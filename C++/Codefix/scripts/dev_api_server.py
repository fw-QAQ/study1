#!/usr/bin/env python3
"""CodeFix-Agent 轻量开发 API 桥接服务。

这个脚本只用于学习和开发阶段：它用 Python 标准库提供 HTTP API，
再把请求转发给现有的 codefix_mvp CLI。后续正式后端可以替换为 C++
HTTP 服务，但前端的接口契约可以先在这里稳定下来。
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
from dataclasses import dataclass
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from typing import Any
from urllib.parse import unquote, urlparse


@dataclass(frozen=True)
class ServerConfig:
    repo_root: Path
    workspace_root: Path
    codefix_bin: Path


class CommandError(RuntimeError):
    """保存 CLI 调用失败时的证据，方便 HTTP 层返回可读错误。"""

    def __init__(self, command: list[str], return_code: int, stdout: str, stderr: str) -> None:
        super().__init__(stderr.strip() or stdout.strip() or f"command failed: {return_code}")
        self.command = command
        self.return_code = return_code
        self.stdout = stdout
        self.stderr = stderr


def default_codefix_bin(repo_root: Path) -> Path:
    """根据当前操作系统选择默认可执行文件路径。

    开发桥接层需要能同时在 Linux 虚拟机和 Windows 本机做语法检查，所以
    这里把平台差异集中处理，避免路由函数里到处判断 .exe 后缀。
    """

    executable = "codefix_mvp.exe" if os.name == "nt" else "codefix_mvp"
    return repo_root / "build" / executable


def json_response(handler: BaseHTTPRequestHandler, status: int, payload: dict[str, Any]) -> None:
    """向浏览器返回 JSON，并统一补上 CORS 头。

    前端现在可能直接从 file:// 打开，也可能以后用静态服务器打开；统一
    设置跨域响应头，可以让开发阶段少被浏览器安全策略打断。
    """

    body = json.dumps(payload, ensure_ascii=False, indent=2).encode("utf-8")
    handler.send_response(status)
    handler.send_header("Content-Type", "application/json; charset=utf-8")
    handler.send_header("Content-Length", str(len(body)))
    handler.send_header("Access-Control-Allow-Origin", "*")
    handler.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
    handler.send_header("Access-Control-Allow-Headers", "Content-Type")
    handler.end_headers()
    handler.wfile.write(body)


def text_response(
    handler: BaseHTTPRequestHandler,
    status: int,
    text: str,
    content_type: str = "text/plain; charset=utf-8",
) -> None:
    """向浏览器返回纯文本内容。

    诊断报告目前还是 Markdown 文本，单独保留文本响应函数，可以避免把
    报告内容塞进 JSON 后再转义，前端展示也更直接。
    """

    body = text.encode("utf-8")
    handler.send_response(status)
    handler.send_header("Content-Type", content_type)
    handler.send_header("Content-Length", str(len(body)))
    handler.send_header("Access-Control-Allow-Origin", "*")
    handler.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
    handler.send_header("Access-Control-Allow-Headers", "Content-Type")
    handler.end_headers()
    handler.wfile.write(body)


def read_json(handler: BaseHTTPRequestHandler) -> dict[str, Any]:
    """读取请求体中的 JSON。

    当前 API 都是小请求，不需要流式解析；集中处理空 body 和格式错误，
    可以让每个路由只关注自己的业务参数。
    """

    length = int(handler.headers.get("Content-Length", "0"))
    if length == 0:
        return {}
    raw = handler.rfile.read(length).decode("utf-8")
    return json.loads(raw)


def sanitize_project_id(value: str) -> str:
    """把用户输入的项目名转换成安全的 workspace 目录名。

    workspace 路径会落到本机文件系统里，所以只允许字母、数字、下划线和
    连字符；这个约束后面接上传接口时也可以复用。
    """

    normalized = re.sub(r"[^A-Za-z0-9_-]+", "_", value.strip())
    normalized = normalized.strip("_-")
    return normalized or "project"


def parse_scalar(value: str) -> Any:
    """把 CLI 的字符串值转换成前端更容易使用的 JSON 值。

    codefix_mvp 为了 CTest 断言输出 key=value；桥接层负责把 true/false、
    数字和列表还原成结构化类型，避免前端到处写字符串判断。
    """

    value = value.strip()
    if value == "true":
        return True
    if value == "false":
        return False
    if re.fullmatch(r"-?\d+", value):
        return int(value)
    if value.startswith("[") and value.endswith("]"):
        inner = value[1:-1].strip()
        if not inner:
            return []
        return [item.strip() for item in inner.split(",") if item.strip()]
    return value


def parse_key_value_output(output: str) -> dict[str, Any]:
    """解析 codefix_mvp 输出的 key=value 文本。

    这个函数是 CLI 和 HTTP 之间的薄适配层：后端核心仍保持命令行可测，
    前端则拿到 JSON，不需要理解终端输出格式。
    """

    result: dict[str, Any] = {}
    for line in output.splitlines():
        if "=" not in line or line.startswith("["):
            continue
        key, value = line.split("=", 1)
        result[key.strip()] = parse_scalar(value)
    return result


def parse_markdown_fields(block: str) -> dict[str, Any]:
    """解析 Markdown 列表中的 `- key: value` 字段。

    ReportGenerator 已经把诊断证据写成稳定章节；这里复用报告文本作为
    HTTP 响应的数据来源，避免在桥接层重新实现一遍诊断业务逻辑。
    """

    fields: dict[str, Any] = {}
    for line in block.splitlines():
        if not line.startswith("- ") or ": " not in line:
            continue
        key, value = line[2:].split(": ", 1)
        fields[key.strip()] = parse_scalar(value)
    return fields


def markdown_section(markdown: str, title: str) -> str:
    """从 Markdown 报告中取出指定二级章节内容。

    报告是人读格式，不是严格数据文件；把章节截取集中在一个函数里，
    后续模板标题调整时只需要改这一处。
    """

    pattern = rf"^## {re.escape(title)}\n\n(?P<body>.*?)(?=^## |\Z)"
    match = re.search(pattern, markdown, flags=re.MULTILINE | re.DOTALL)
    return match.group("body") if match else ""


def infer_context_lines(content: str) -> tuple[int, int]:
    """从代码上下文文本中推断起止行。

    ReportGenerator 写出的上下文已经包含 `行号 | 内容`，桥接层只补齐
    前端需要的 start_line/end_line 字段，不改变报告原文。
    """

    numbers = [int(match.group(1)) for match in re.finditer(r"^\s*(\d+)\s*\|", content, re.MULTILINE)]
    if not numbers:
        return 0, 0
    return min(numbers), max(numbers)


def parse_report(report_path: Path) -> dict[str, Any]:
    """把 diagnosis.md 转换成前端工作台需要的结构化数据。

    当前 MVP 的完整诊断证据已经落在 Markdown 报告中；桥接层读取它并拆出
    build、errors、contexts、diagnoses，保证前端能直接复用现有诊断闭环。
    """

    if not report_path.exists():
        return {"build": {}, "errors": [], "contexts": [], "diagnoses": []}

    markdown = report_path.read_text(encoding="utf-8", errors="replace")
    build_fields = parse_markdown_fields(markdown_section(markdown, "Build Evidence"))
    build = {
        "builder": build_fields.get("builder", ""),
        "timeout_seconds": build_fields.get("timeout_seconds", 0),
        "configure_command": build_fields.get("configure_command", ""),
        "build_command": build_fields.get("build_command", ""),
        "configure_exit_code": build_fields.get("configure_exit_code", 0),
        "build_exit_code": build_fields.get("build_exit_code", 0),
        "configure_timed_out": build_fields.get("configure_timed_out", False),
        "build_timed_out": build_fields.get("build_timed_out", False),
        "success": build_fields.get("success", False),
        "configure_log_path": build_fields.get("configure_log", ""),
        "build_log_path": build_fields.get("build_log", ""),
    }

    errors: list[dict[str, Any]] = []
    contexts: list[dict[str, Any]] = []
    diagnoses: list[dict[str, Any]] = []
    error_details = markdown_section(markdown, "Error Details")
    error_pattern = r"^### Error \d+: (?P<title>[^\n]+)\n\n(?P<body>.*?)(?=^### Error |\Z)"
    for match in re.finditer(error_pattern, error_details, flags=re.MULTILINE | re.DOTALL):
        body = match.group("body")
        fields = parse_markdown_fields(body)
        raw_match = re.search(r"Raw snippet:\n\n```text\n(?P<raw>.*?)\n```", body, flags=re.DOTALL)
        context_match = re.search(r"Code context:\n\n```cpp\n(?P<context>.*?)```", body, flags=re.DOTALL)
        diagnosis_block = body.split("Diagnosis:\n\n", 1)[1] if "Diagnosis:\n\n" in body else ""
        diagnosis_fields = parse_markdown_fields(diagnosis_block)

        error_file = str(fields.get("file", ""))
        errors.append(
            {
                "file": error_file,
                "line": fields.get("line", 0),
                "column": fields.get("column", 0),
                "level": fields.get("level", ""),
                "error_type": fields.get("type", match.group("title")),
                "message": fields.get("message", ""),
                "raw_snippet": raw_match.group("raw") if raw_match else "",
            }
        )

        context_content = context_match.group("context") if context_match else ""
        start_line, end_line = infer_context_lines(context_content)
        contexts.append(
            {
                "file": error_file,
                "start_line": start_line,
                "end_line": end_line,
                "content": context_content,
            }
        )

        diagnoses.append(
            {
                "error_reason": diagnosis_fields.get("reason", ""),
                "impact": diagnosis_fields.get("impact", ""),
                "fix_suggestion": diagnosis_fields.get("fix_suggestion", ""),
                "suggested_code": diagnosis_fields.get("suggested_code", ""),
                "test_suggestion": diagnosis_fields.get("test_suggestion", ""),
                "confidence": diagnosis_fields.get("confidence", ""),
            }
        )

    return {
        "build": build,
        "errors": errors,
        "contexts": contexts,
        "diagnoses": diagnoses,
    }


def parse_test_flow(output: str) -> dict[str, Any]:
    """把 test-flow 的 CLI 输出转换成前端测试区数据。

    测试生成和测试执行在 CLI 中是两个独立结果；HTTP 响应也保留 generation
    和 run 两块，让前端能区分“没有生成测试”和“测试执行失败”。
    """

    kv = parse_key_value_output(output)
    function_count = int(kv.get("generated_function_count", 0) or 0)
    generated_functions = [
        kv[f"generated_function.{index}"]
        for index in range(function_count)
        if f"generated_function.{index}" in kv
    ]
    return {
        "generation": {
            "success": kv.get("test_generation_success", False),
            "test_project_dir": kv.get("test_project_dir", ""),
            "test_source_path": kv.get("test_source", ""),
            "cmake_lists_path": kv.get("test_cmake", ""),
            "generated_functions": generated_functions,
            "message": kv.get("test_message", ""),
        },
        "run": {
            "success": kv.get("test_success", False),
            "configure_exit_code": kv.get("test_configure_exit_code", 0),
            "build_exit_code": kv.get("test_build_exit_code", 0),
            "ctest_exit_code": kv.get("ctest_exit_code", 0),
            "total_tests": kv.get("total_tests", 0),
            "passed_tests": kv.get("passed_tests", 0),
            "failed_tests": kv.get("failed_tests", 0),
            "configure_log_path": kv.get("test_configure_log", ""),
            "build_log_path": kv.get("test_build_log", ""),
            "ctest_log_path": kv.get("ctest_log", ""),
        },
    }


class CodeFixApiHandler(BaseHTTPRequestHandler):
    """把 HTTP 请求映射到 codefix_mvp CLI 命令。

    这个 Handler 不承载诊断算法，只做路由、参数校验、命令调用和输出转换；
    业务能力仍然留在已测试过的 C++ 模块里。
    """

    server: HTTPServer

    def do_OPTIONS(self) -> None:
        self.send_response(204)
        self.send_header("Access-Control-Allow-Origin", "*")
        self.send_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
        self.send_header("Access-Control-Allow-Headers", "Content-Type")
        self.end_headers()

    def do_GET(self) -> None:
        try:
            path = urlparse(self.path).path
            if path == "/api/health":
                self.handle_health()
                return
            parts = self.path_parts(path)
            if len(parts) == 5 and parts[:2] == ["api", "projects"] and parts[3:] == ["report", "markdown"]:
                self.handle_report(parts[2])
                return
            json_response(self, 404, {"error": "not found"})
        except Exception as error:  # noqa: BLE001 - 开发服务需要把异常转成可读 HTTP 响应。
            self.handle_exception(error)

    def do_POST(self) -> None:
        try:
            path = urlparse(self.path).path
            parts = self.path_parts(path)
            if parts == ["api", "projects", "import"]:
                self.handle_import_project()
                return
            if len(parts) == 4 and parts[:2] == ["api", "projects"] and parts[3] == "scan":
                self.handle_scan(parts[2])
                return
            if len(parts) == 4 and parts[:2] == ["api", "projects"] and parts[3] == "diagnose":
                self.handle_diagnose(parts[2])
                return
            if len(parts) == 5 and parts[:2] == ["api", "projects"] and parts[3:] == ["tests", "flow"]:
                self.handle_test_flow(parts[2])
                return
            json_response(self, 404, {"error": "not found"})
        except Exception as error:  # noqa: BLE001 - 开发服务需要把异常转成可读 HTTP 响应。
            self.handle_exception(error)

    def log_message(self, format: str, *args: Any) -> None:
        """压缩默认访问日志。

        桥接服务会在教学时频繁请求，保留一行简短日志即可，避免终端输出淹没
        codefix_mvp 的关键证据。
        """

        print(f"{self.address_string()} - {format % args}")

    def path_parts(self, path: str) -> list[str]:
        """把 URL path 拆成已解码的片段。"""

        return [unquote(part) for part in path.strip("/").split("/") if part]

    @property
    def config(self) -> ServerConfig:
        return self.server.config  # type: ignore[attr-defined]

    def project_dir(self, project_id: str) -> Path:
        """返回项目 workspace 目录。"""

        return self.config.workspace_root / sanitize_project_id(project_id)

    def source_dir(self, project_id: str) -> Path:
        """返回项目源码目录。

        前端导入项目后，所有扫描、诊断和测试都读取 workspace/source；
        这样真实项目路径和 CodeFix 的工作区可以清晰分离。
        """

        return self.project_dir(project_id) / "source"

    def run_codefix(self, args: list[str], allow_failure: bool = False) -> subprocess.CompletedProcess[str]:
        """调用 codefix_mvp 并返回 stdout/stderr。

        诊断命令在发现构建失败时会返回非零退出码，但这正是我们要展示的
        结果，所以 allow_failure 用来区分“业务失败”和“桥接层错误”。
        """

        command = [str(self.config.codefix_bin), *args]
        completed = subprocess.run(
            command,
            cwd=self.config.repo_root,
            text=True,
            encoding="utf-8",
            errors="replace",
            capture_output=True,
            check=False,
        )
        if completed.returncode != 0 and not allow_failure:
            raise CommandError(command, completed.returncode, completed.stdout, completed.stderr)
        return completed

    def handle_health(self) -> None:
        """返回桥接服务自身状态。"""

        json_response(
            self,
            200,
            {
                "status": "ok",
                "service": "codefix_dev_api",
                "codefix_bin": str(self.config.codefix_bin),
                "codefix_bin_exists": self.config.codefix_bin.exists(),
                "workspace_root": str(self.config.workspace_root),
            },
        )

    def handle_import_project(self) -> None:
        """导入一个本机源码目录到 CodeFix workspace。

        当前阶段先支持服务器路径导入，不做 zip 上传；这已经足够让 VS Code
        远程虚拟机里的项目进入后端诊断闭环。
        """

        payload = read_json(self)
        source_path_text = str(payload.get("sourcePath", "")).strip()
        if not source_path_text:
            json_response(self, 400, {"error": "sourcePath is required"})
            return

        source_path = Path(source_path_text)
        if not source_path.is_absolute():
            source_path = self.config.repo_root / source_path

        raw_name = str(payload.get("name", "")).strip() or source_path.name
        project_id = sanitize_project_id(raw_name)
        completed = self.run_codefix(
            ["import-source", project_id, str(source_path), str(self.config.workspace_root)]
        )
        kv = parse_key_value_output(completed.stdout)
        json_response(
            self,
            200,
            {
                "id": project_id,
                "name": raw_name,
                "sourcePath": kv.get("source_dir", str(self.source_dir(project_id))),
                "workspace": kv.get("project_root", str(self.project_dir(project_id))),
            },
        )

    def handle_scan(self, project_id: str) -> None:
        """扫描已导入项目的源码结构。"""

        source_dir = self.source_dir(project_id)
        completed = self.run_codefix(["scan", str(source_dir)])
        json_response(self, 200, parse_key_value_output(completed.stdout))

    def handle_diagnose(self, project_id: str) -> None:
        """运行完整诊断并返回前端需要的结构化结果。

        codefix_mvp run 在构建失败时返回非零码，但诊断报告仍会生成；因此
        这里允许非零退出码，再从 stdout 和 diagnosis.md 中提取证据。
        """

        source_dir = self.source_dir(project_id)
        project_dir = self.project_dir(project_id)
        completed = self.run_codefix(["run", str(source_dir), str(project_dir)], allow_failure=True)
        kv = parse_key_value_output(completed.stdout)
        progress = [line for line in completed.stdout.splitlines() if line.startswith("[")]
        report_path = Path(str(kv.get("report", project_dir / "reports" / "diagnosis.md")))
        parsed_report = parse_report(report_path)
        json_response(
            self,
            200,
            {
                "progress": progress,
                "build": parsed_report["build"],
                "errors": parsed_report["errors"],
                "contexts": parsed_report["contexts"],
                "diagnoses": parsed_report["diagnoses"],
                "report_path": str(report_path),
                "exit_code": completed.returncode,
            },
        )

    def handle_test_flow(self, project_id: str) -> None:
        """运行测试生成和 CTest 执行闭环。"""

        source_dir = self.source_dir(project_id)
        project_dir = self.project_dir(project_id)
        completed = self.run_codefix(["test-flow", str(source_dir), str(project_dir)], allow_failure=True)
        payload = parse_test_flow(completed.stdout)
        payload["exit_code"] = completed.returncode
        json_response(self, 200, payload)

    def handle_report(self, project_id: str) -> None:
        """读取项目诊断报告 Markdown。"""

        report_path = self.project_dir(project_id) / "reports" / "diagnosis.md"
        if not report_path.exists():
            text_response(self, 404, "diagnosis report not found")
            return
        text_response(self, 200, report_path.read_text(encoding="utf-8", errors="replace"))

    def handle_exception(self, error: Exception) -> None:
        """把异常转换成开发期可读的 HTTP 错误。"""

        if isinstance(error, json.JSONDecodeError):
            json_response(self, 400, {"error": "invalid json", "detail": str(error)})
            return
        if isinstance(error, CommandError):
            json_response(
                self,
                500,
                {
                    "error": "codefix command failed",
                    "detail": str(error),
                    "command": error.command,
                    "return_code": error.return_code,
                    "stdout": error.stdout,
                    "stderr": error.stderr,
                },
            )
            return
        json_response(self, 500, {"error": "internal error", "detail": str(error)})


def parse_args() -> argparse.Namespace:
    """解析开发服务器启动参数。"""

    repo_root = Path(__file__).resolve().parents[1]
    parser = argparse.ArgumentParser(description="Run the CodeFix-Agent lightweight development API.")
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=8765)
    parser.add_argument("--repo-root", type=Path, default=repo_root)
    parser.add_argument("--workspace-root", type=Path)
    parser.add_argument("--codefix-bin", type=Path)
    return parser.parse_args()


def serve(args: argparse.Namespace) -> None:
    """启动 HTTP 服务。

    服务只绑定本机地址，适合 VS Code SSH 远程开发时通过端口转发访问；这比
    一开始开放到局域网更保守，也更符合当前学习阶段。
    """

    repo_root = args.repo_root.resolve()
    workspace_root = (args.workspace_root or repo_root / "workspace" / "projects").resolve()
    codefix_bin = (args.codefix_bin or default_codefix_bin(repo_root)).resolve()
    workspace_root.mkdir(parents=True, exist_ok=True)

    config = ServerConfig(
        repo_root=repo_root,
        workspace_root=workspace_root,
        codefix_bin=codefix_bin,
    )
    server = HTTPServer((args.host, args.port), CodeFixApiHandler)
    server.config = config  # type: ignore[attr-defined]
    print(f"CodeFix dev API listening on http://{args.host}:{args.port}/api")
    print(f"repo_root={config.repo_root}")
    print(f"workspace_root={config.workspace_root}")
    print(f"codefix_bin={config.codefix_bin}")
    server.serve_forever()


if __name__ == "__main__":
    serve(parse_args())
