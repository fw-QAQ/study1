#include "codefix/DiagnosisService.h"
#include "codefix/FileManager.h"
#include "codefix/ProjectScanner.h"
#include "codefix/TestGenerator.h"
#include "codefix/TestRunner.h"
#include "codefix/Version.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct ServerOptions {
    std::string host = "127.0.0.1";
    int port = 8765;
    std::filesystem::path workspace_root = "workspace/projects";
};

struct HttpRequest {
    std::string method;
    std::string path;
    std::string version;
    std::map<std::string, std::string> headers;
    std::string body;
};

// print_usage 输出 codefix_server 的启动参数。
// 把帮助文本独立出来，是为了让 main 保持“解析参数 -> 启动服务”的清晰结构，后续参数增多时不污染服务逻辑。
void print_usage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " [--host 127.0.0.1] [--port 8765] "
              << "[--workspace-root workspace/projects]\n\n"
              << "Example:\n"
              << "  " << program << " --host 127.0.0.1 --port 8765\n";
}

// parse_int_arg 把命令行端口转换成整数并做基础校验。
// 端口解析集中在这里，可以避免启动参数错误变成 bind 阶段才出现的模糊系统错误。
int parse_int_arg(const std::string& text, const std::string& name) {
    try {
        const int value = std::stoi(text);
        if (value <= 0 || value > 65535) {
            throw std::out_of_range(name);
        }
        return value;
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid " + name + ": " + text);
    }
}

// parse_options 解析 C++ HTTP 服务的最小启动配置。
// 第 13 阶段只需要 host、port 和 workspace_root；后续接入任务队列或数据库时再扩展参数。
ServerOptions parse_options(int argc, char** argv) {
    ServerOptions options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            print_usage(argv[0]);
            std::exit(0);
        }
        if (arg == "--host" && i + 1 < argc) {
            options.host = argv[++i];
        } else if (arg == "--port" && i + 1 < argc) {
            options.port = parse_int_arg(argv[++i], "port");
        } else if (arg == "--workspace-root" && i + 1 < argc) {
            options.workspace_root = argv[++i];
        } else {
            throw std::invalid_argument("unknown or incomplete option: " + arg);
        }
    }
    return options;
}

// trim 去掉 HTTP 头字段和值两侧的空白字符。
// 请求解析会频繁处理 header 行，集中清理可以让 Content-Length 等字段读取更稳定。
std::string trim(const std::string& value) {
    const auto begin = std::find_if_not(value.begin(), value.end(), [](unsigned char ch) {
        return std::isspace(ch);
    });
    const auto end = std::find_if_not(value.rbegin(), value.rend(), [](unsigned char ch) {
        return std::isspace(ch);
    }).base();
    if (begin >= end) {
        return "";
    }
    return std::string(begin, end);
}

// lower_copy 把 HTTP header 名称统一成小写。
// HTTP 头字段大小写不敏感，统一格式后路由和 body 读取逻辑就不用处理多种写法。
std::string lower_copy(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    return value;
}

// json_escape 处理 JSON 字符串中的特殊字符。
// 当前服务还没有引入 JSON 库，先用小函数保证 health 响应里的路径不会破坏 JSON 格式。
std::string json_escape(const std::string& value) {
    std::ostringstream out;
    for (const unsigned char ch : value) {
        switch (ch) {
            case '"':
                out << "\\\"";
                break;
            case '\\':
                out << "\\\\";
                break;
            case '\n':
                out << "\\n";
                break;
            case '\r':
                out << "\\r";
                break;
            case '\t':
                out << "\\t";
                break;
            default:
                if (ch < 0x20) {
                    out << "\\u00";
                    const char* hex = "0123456789abcdef";
                    out << hex[(ch >> 4) & 0x0f] << hex[ch & 0x0f];
                } else {
                    out << static_cast<char>(ch);
                }
                break;
        }
    }
    return out.str();
}

// json_unescape_string 解析当前接口需要的 JSON 字符串转义。
// 第 14 阶段只读取 name 和 sourcePath 两个字符串字段，所以先实现足够小的解析范围，避免引入新依赖。
std::string json_unescape_string(const std::string& value) {
    std::ostringstream out;
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (value[i] != '\\' || i + 1 >= value.size()) {
            out << value[i];
            continue;
        }

        const char escaped = value[++i];
        switch (escaped) {
            case '"':
                out << '"';
                break;
            case '\\':
                out << '\\';
                break;
            case '/':
                out << '/';
                break;
            case 'n':
                out << '\n';
                break;
            case 'r':
                out << '\r';
                break;
            case 't':
                out << '\t';
                break;
            default:
                out << escaped;
                break;
        }
    }
    return out.str();
}

// extract_json_string_field 从简单 JSON 对象中读取字符串字段。
// 这是 POST /api/projects/import 的临时轻量解析器，后续接口复杂后可以替换为正式 JSON 库而不影响路由层设计。
std::string extract_json_string_field(const std::string& body,
                                      const std::string& field,
                                      bool required) {
    const std::string quoted_field = "\"" + field + "\"";
    const auto field_pos = body.find(quoted_field);
    if (field_pos == std::string::npos) {
        if (required) {
            throw std::invalid_argument(field + " is required");
        }
        return "";
    }

    const auto colon_pos = body.find(':', field_pos + quoted_field.size());
    if (colon_pos == std::string::npos) {
        throw std::invalid_argument("invalid JSON field: " + field);
    }

    auto value_pos = colon_pos + 1;
    while (value_pos < body.size() && std::isspace(static_cast<unsigned char>(body[value_pos]))) {
        ++value_pos;
    }
    if (value_pos >= body.size() || body[value_pos] != '"') {
        throw std::invalid_argument(field + " must be a JSON string");
    }

    std::string raw_value;
    bool escaped = false;
    for (std::size_t i = value_pos + 1; i < body.size(); ++i) {
        const char ch = body[i];
        if (escaped) {
            raw_value.push_back('\\');
            raw_value.push_back(ch);
            escaped = false;
            continue;
        }
        if (ch == '\\') {
            escaped = true;
            continue;
        }
        if (ch == '"') {
            return json_unescape_string(raw_value);
        }
        raw_value.push_back(ch);
    }

    throw std::invalid_argument("unterminated JSON string field: " + field);
}

// sanitize_project_id 生成和 FileManager 兼容的项目目录编号。
// HTTP 响应需要返回最终项目 id，因此服务层也要用相同规则把用户输入收敛成安全目录名。
std::string sanitize_project_id(const std::string& value) {
    std::string normalized;
    for (const unsigned char ch : value) {
        if (std::isalnum(ch) || ch == '-' || ch == '_') {
            normalized.push_back(static_cast<char>(ch));
        } else {
            normalized.push_back('_');
        }
    }
    while (!normalized.empty() && (normalized.front() == '_' || normalized.front() == '-')) {
        normalized.erase(normalized.begin());
    }
    while (!normalized.empty() && (normalized.back() == '_' || normalized.back() == '-')) {
        normalized.pop_back();
    }
    return normalized.empty() ? "project" : normalized;
}

// split_path 把 URL path 拆成路由片段。
// scan endpoint 需要识别 /api/projects/{id}/scan，这里先不做复杂路由框架，用小函数保持路径匹配清晰。
std::vector<std::string> split_path(const std::string& path) {
    std::vector<std::string> parts;
    std::string current;
    for (const char ch : path) {
        if (ch == '/') {
            if (!current.empty()) {
                parts.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(ch);
        }
    }
    if (!current.empty()) {
        parts.push_back(current);
    }
    return parts;
}

// make_http_response 统一生成 HTTP 响应文本。
// CORS、Content-Length 和 Connection 等协议细节集中在这里，后续新增接口时只需要关注状态码和响应体。
std::string make_http_response(int status_code,
                               const std::string& reason,
                               const std::string& content_type,
                               const std::string& body) {
    std::ostringstream response;
    response << "HTTP/1.1 " << status_code << ' ' << reason << "\r\n";
    response << "Content-Type: " << content_type << "\r\n";
    response << "Content-Length: " << body.size() << "\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    response << "Access-Control-Allow-Headers: Content-Type\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    response << body;
    return response.str();
}

// make_empty_options_response 返回浏览器 CORS 预检响应。
// 前端从 file:// 或静态页面访问本地服务时可能触发 OPTIONS，先支持它能避免后续调试被跨域问题阻塞。
std::string make_empty_options_response() {
    std::ostringstream response;
    response << "HTTP/1.1 204 No Content\r\n";
    response << "Content-Length: 0\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    response << "Access-Control-Allow-Headers: Content-Type\r\n";
    response << "Connection: close\r\n";
    response << "\r\n";
    return response.str();
}

// make_json_error 生成统一错误响应。
// 即使当前只实现 health，错误也保持 JSON 格式，方便前端 api.js 用同一种方式显示失败信息。
std::string make_json_error(int status_code, const std::string& reason, const std::string& message) {
    const std::string body = "{\n  \"error\": \"" + json_escape(message) + "\"\n}\n";
    return make_http_response(status_code, reason, "application/json; charset=utf-8", body);
}

// append_json_string_array 用统一格式输出字符串数组字段。
// ProjectScan 有多组路径列表，集中序列化可以避免每个字段手写循环时出现逗号或转义错误。
void append_json_string_array(std::ostringstream& body,
                              const std::string& name,
                              const std::vector<std::string>& values,
                              bool trailing_comma) {
    body << "  \"" << name << "\": [";
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i > 0) {
            body << ", ";
        }
        body << "\"" << json_escape(values[i]) << "\"";
    }
    body << "]";
    if (trailing_comma) {
        body << ",";
    }
    body << "\n";
}

// append_diagnosis_progress_array 把诊断长任务阶段写成前端兼容数组。
// 进度文本由 DiagnosisService 回调产生，HTTP 层只负责保留展示协议，避免服务层直接依赖 Web 响应格式。
void append_diagnosis_progress_array(std::ostringstream& body,
                                     const std::vector<std::string>& progress) {
    body << "  \"progress\": [";
    for (std::size_t i = 0; i < progress.size(); ++i) {
        if (i > 0) {
            body << ", ";
        }
        body << "\"" << json_escape(progress[i]) << "\"";
    }
    body << "],\n";
}

// append_build_json 把 BuildRunner 的证据转换成 diagnose 接口中的 build 对象。
// 构建失败是诊断任务的正常业务结果，所以这里完整保留命令、退出码和日志路径，而不是只返回 success。
void append_build_json(std::ostringstream& body, const codefix::BuildResult& build) {
    body << "  \"build\": {\n";
    body << "    \"builder\": \"" << json_escape(build.builder) << "\",\n";
    body << "    \"timeout_seconds\": " << build.timeout_seconds << ",\n";
    body << "    \"configure_command\": \"" << json_escape(build.configure_command) << "\",\n";
    body << "    \"build_command\": \"" << json_escape(build.build_command) << "\",\n";
    body << "    \"configure_exit_code\": " << build.configure_exit_code << ",\n";
    body << "    \"build_exit_code\": " << build.build_exit_code << ",\n";
    body << "    \"configure_timed_out\": " << (build.configure_timed_out ? "true" : "false") << ",\n";
    body << "    \"build_timed_out\": " << (build.build_timed_out ? "true" : "false") << ",\n";
    body << "    \"success\": " << (build.success ? "true" : "false") << ",\n";
    body << "    \"configure_log_path\": \"" << json_escape(build.configure_log_path) << "\",\n";
    body << "    \"build_log_path\": \"" << json_escape(build.build_log_path) << "\"\n";
    body << "  },\n";
}

// append_errors_json 序列化 LogParser 产出的结构化错误列表。
// 前端需要按错误切换上下文和诊断卡片，因此 HTTP 层直接暴露稳定字段，而不让浏览器解析原始编译日志。
void append_errors_json(std::ostringstream& body, const std::vector<codefix::BuildError>& errors) {
    body << "  \"errors\": [\n";
    for (std::size_t i = 0; i < errors.size(); ++i) {
        const auto& error = errors[i];
        body << "    {\n";
        body << "      \"file\": \"" << json_escape(error.file) << "\",\n";
        body << "      \"line\": " << error.line << ",\n";
        body << "      \"column\": " << error.column << ",\n";
        body << "      \"level\": \"" << json_escape(error.level) << "\",\n";
        body << "      \"error_type\": \"" << json_escape(error.error_type) << "\",\n";
        body << "      \"message\": \"" << json_escape(error.message) << "\",\n";
        body << "      \"raw_snippet\": \"" << json_escape(error.raw_snippet) << "\"\n";
        body << "    }";
        if (i + 1 < errors.size()) {
            body << ",";
        }
        body << "\n";
    }
    body << "  ],\n";
}

// append_contexts_json 序列化错误附近的源码上下文。
// 这部分来自 CodeContextReader，HTTP 层保持原始行号文本，方便前端直接展示并和 Markdown 报告互相对照。
void append_contexts_json(std::ostringstream& body, const std::vector<codefix::CodeContext>& contexts) {
    body << "  \"contexts\": [\n";
    for (std::size_t i = 0; i < contexts.size(); ++i) {
        const auto& context = contexts[i];
        body << "    {\n";
        body << "      \"file\": \"" << json_escape(context.file) << "\",\n";
        body << "      \"start_line\": " << context.start_line << ",\n";
        body << "      \"end_line\": " << context.end_line << ",\n";
        body << "      \"content\": \"" << json_escape(context.content) << "\"\n";
        body << "    }";
        if (i + 1 < contexts.size()) {
            body << ",";
        }
        body << "\n";
    }
    body << "  ],\n";
}

// append_diagnoses_json 序列化 AgentService 生成的修复建议。
// 诊断结果按字段拆开返回，是为了让前端分别展示原因、影响、修复建议和验证建议，而不是依赖一整段文本。
void append_diagnoses_json(std::ostringstream& body, const std::vector<codefix::Diagnosis>& diagnoses) {
    body << "  \"diagnoses\": [\n";
    for (std::size_t i = 0; i < diagnoses.size(); ++i) {
        const auto& diagnosis = diagnoses[i];
        body << "    {\n";
        body << "      \"error_reason\": \"" << json_escape(diagnosis.error_reason) << "\",\n";
        body << "      \"impact\": \"" << json_escape(diagnosis.impact) << "\",\n";
        body << "      \"fix_suggestion\": \"" << json_escape(diagnosis.fix_suggestion) << "\",\n";
        body << "      \"suggested_code\": \"" << json_escape(diagnosis.suggested_code) << "\",\n";
        body << "      \"test_suggestion\": \"" << json_escape(diagnosis.test_suggestion) << "\",\n";
        body << "      \"confidence\": \"" << json_escape(diagnosis.confidence) << "\"\n";
        body << "    }";
        if (i + 1 < diagnoses.size()) {
            body << ",";
        }
        body << "\n";
    }
    body << "  ],\n";
}

// append_test_generation_json 序列化 TestGenerator 的输出。
// 测试生成和测试执行是两个阶段，前端需要分别展示生成文件、候选函数和失败原因，所以这里保留 generation 对象。
void append_test_generation_json(std::ostringstream& body, const codefix::TestGenerationResult& generation) {
    body << "  \"generation\": {\n";
    body << "    \"success\": " << (generation.success ? "true" : "false") << ",\n";
    body << "    \"test_project_dir\": \"" << json_escape(generation.test_project_dir) << "\",\n";
    body << "    \"test_source_path\": \"" << json_escape(generation.test_source_path) << "\",\n";
    body << "    \"cmake_lists_path\": \"" << json_escape(generation.cmake_lists_path) << "\",\n";
    body << "    \"generated_functions\": [";
    for (std::size_t i = 0; i < generation.generated_functions.size(); ++i) {
        if (i > 0) {
            body << ", ";
        }
        body << "\"" << json_escape(generation.generated_functions[i]) << "\"";
    }
    body << "],\n";
    body << "    \"message\": \"" << json_escape(generation.message) << "\"\n";
    body << "  },\n";
}

// append_test_run_json 序列化 TestRunner 的执行证据。
// CTest 的配置、构建和运行可能分别失败，拆开返回退出码和日志路径可以帮助前端定位是哪一步出问题。
void append_test_run_json(std::ostringstream& body, const codefix::TestRunResult& run) {
    body << "  \"run\": {\n";
    body << "    \"success\": " << (run.success ? "true" : "false") << ",\n";
    body << "    \"configure_exit_code\": " << run.configure_exit_code << ",\n";
    body << "    \"build_exit_code\": " << run.build_exit_code << ",\n";
    body << "    \"ctest_exit_code\": " << run.ctest_exit_code << ",\n";
    body << "    \"total_tests\": " << run.total_tests << ",\n";
    body << "    \"passed_tests\": " << run.passed_tests << ",\n";
    body << "    \"failed_tests\": " << run.failed_tests << ",\n";
    body << "    \"configure_log_path\": \"" << json_escape(run.configure_log_path) << "\",\n";
    body << "    \"build_log_path\": \"" << json_escape(run.build_log_path) << "\",\n";
    body << "    \"ctest_log_path\": \"" << json_escape(run.ctest_log_path) << "\"\n";
    body << "  },\n";
}

// make_health_body 生成和开发 bridge 兼容的 health JSON。
// C++ 服务已经直接运行在 codefix_core 进程内，所以保留 codefix_bin_exists 字段为 true，用来兼容现有前端展示。
std::string make_health_body(const ServerOptions& options) {
    const auto workspace_root = std::filesystem::absolute(options.workspace_root).lexically_normal();
    std::ostringstream body;
    body << "{\n";
    body << "  \"status\": \"ok\",\n";
    body << "  \"service\": \"codefix_server\",\n";
    body << "  \"version\": \"" << codefix::kVersion << "\",\n";
    body << "  \"codefix_bin\": \"in-process:codefix_core\",\n";
    body << "  \"codefix_bin_exists\": true,\n";
    body << "  \"workspace_root\": \"" << json_escape(workspace_root.string()) << "\"\n";
    body << "}\n";
    return body.str();
}

// make_test_flow_body 组合测试生成与测试执行的 HTTP 响应。
// 这个响应沿用 Python bridge 的 generation/run 分层契约，让前端无需知道底层已经从 CLI 迁到 C++ 服务。
std::string make_test_flow_body(const codefix::TestGenerationResult& generation,
                                const codefix::TestRunResult& run) {
    std::ostringstream body;
    body << "{\n";
    append_test_generation_json(body, generation);
    append_test_run_json(body, run);
    body << "  \"exit_code\": " << (generation.success && run.success ? 0 : 1) << "\n";
    body << "}\n";
    return body.str();
}

// make_scan_body 把 ProjectScanner 的结构化结果转换成前端兼容 JSON。
// 字段名刻意沿用 Python bridge 的 snake_case 格式，这样 frontend/api.js 不需要区分服务实现。
std::string make_scan_body(const codefix::ProjectScan& scan) {
    std::ostringstream body;
    body << "{\n";
    body << "  \"project_type\": \"" << json_escape(scan.project_type) << "\",\n";
    body << "  \"source_files\": " << scan.source_files << ",\n";
    body << "  \"header_files\": " << scan.header_files << ",\n";
    body << "  \"has_cmake\": " << (scan.has_cmake ? "true" : "false") << ",\n";
    body << "  \"has_makefile\": " << (scan.has_makefile ? "true" : "false") << ",\n";
    body << "  \"has_main\": " << (scan.has_main ? "true" : "false") << ",\n";
    body << "  \"has_tests\": " << (scan.has_tests ? "true" : "false") << ",\n";
    append_json_string_array(body, "build_files", scan.build_files, true);
    append_json_string_array(body, "source_paths", scan.source_paths, true);
    append_json_string_array(body, "header_paths", scan.header_paths, true);
    append_json_string_array(body, "main_files", scan.main_files, true);
    append_json_string_array(body, "test_dirs", scan.test_dirs, false);
    body << "}\n";
    return body.str();
}

// make_diagnosis_body 把完整诊断结果转换成前端工作台使用的 JSON。
// C++ 服务已经拿到结构化模型，因此不再像 Python bridge 那样反向解析 Markdown，减少报告模板变动带来的耦合。
std::string make_diagnosis_body(const codefix::DiagnosisRunResult& result,
                                const std::vector<std::string>& progress,
                                const std::string& project_id) {
    std::ostringstream body;
    body << "{\n";
    append_diagnosis_progress_array(body, progress);
    append_build_json(body, result.build);
    append_errors_json(body, result.errors);
    append_contexts_json(body, result.contexts);
    append_diagnoses_json(body, result.diagnoses);
    body << "  \"report_url\": \"/api/projects/" << json_escape(project_id)
         << "/report/markdown\",\n";
    body << "  \"exit_code\": " << (result.build.success ? 0 : 1) << "\n";
    body << "}\n";
    return body.str();
}

// read_text_file 读取 UTF-8 文本文件的完整内容。
// 报告接口需要原样返回 Markdown，所以这里不做结构化解析，只把文件读取边界集中封装，方便后续扩展缓存或大小限制。
std::string read_text_file(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("failed to read file: " + path.string());
    }

    std::ostringstream buffer;
    buffer << input.rdbuf();
    return buffer.str();
}

// parse_http_request 解析请求行、HTTP 头和 body。
// 第 14 阶段开始需要读取 JSON 请求体，所以请求解析从“只看第一行”扩展为完整支持 Content-Length。
HttpRequest parse_http_request(const std::string& raw_request) {
    const auto header_end = raw_request.find("\r\n\r\n");
    const auto header_text = raw_request.substr(0, header_end == std::string::npos ? raw_request.size() : header_end);

    std::istringstream header_input(header_text);
    std::string first_line;
    std::getline(header_input, first_line);
    if (!first_line.empty() && first_line.back() == '\r') {
        first_line.pop_back();
    }

    std::istringstream input(first_line);
    HttpRequest request;
    input >> request.method >> request.path >> request.version;
    if (request.method.empty() || request.path.empty()) {
        throw std::invalid_argument("invalid HTTP request line");
    }
    const auto query_pos = request.path.find('?');
    if (query_pos != std::string::npos) {
        request.path = request.path.substr(0, query_pos);
    }

    std::string header_line;
    while (std::getline(header_input, header_line)) {
        if (!header_line.empty() && header_line.back() == '\r') {
            header_line.pop_back();
        }
        const auto colon_pos = header_line.find(':');
        if (colon_pos == std::string::npos) {
            continue;
        }
        const auto key = lower_copy(trim(header_line.substr(0, colon_pos)));
        const auto value = trim(header_line.substr(colon_pos + 1));
        request.headers[key] = value;
    }

    if (header_end != std::string::npos) {
        request.body = raw_request.substr(header_end + 4);
    }
    return request;
}

// content_length_from_headers 读取请求头里的 Content-Length。
// POST 接口必须知道 body 长度，单独封装可以让 socket 读取逻辑和路由逻辑分开。
std::size_t content_length_from_headers(const HttpRequest& request) {
    const auto it = request.headers.find("content-length");
    if (it == request.headers.end() || it->second.empty()) {
        return 0;
    }
    try {
        return static_cast<std::size_t>(std::stoul(it->second));
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid Content-Length");
    }
}

// read_http_request 读取完整 HTTP 请求。
// recv 可能一次拿不到完整 body，所以这里根据 Content-Length 循环读取，保证 import 接口拿到完整 JSON。
std::string read_http_request(int client_fd) {
    std::string raw_request;
    char buffer[4096]{};

    while (raw_request.find("\r\n\r\n") == std::string::npos) {
        const auto bytes_read = ::recv(client_fd, buffer, sizeof(buffer), 0);
        if (bytes_read <= 0) {
            return raw_request;
        }
        raw_request.append(buffer, static_cast<std::size_t>(bytes_read));
    }

    const auto header_end = raw_request.find("\r\n\r\n");
    const auto request = parse_http_request(raw_request);
    const auto expected_size = header_end + 4 + content_length_from_headers(request);
    while (raw_request.size() < expected_size) {
        const auto bytes_read = ::recv(client_fd, buffer, sizeof(buffer), 0);
        if (bytes_read <= 0) {
            break;
        }
        raw_request.append(buffer, static_cast<std::size_t>(bytes_read));
    }
    return raw_request;
}

// handle_import_project 处理项目目录导入请求。
// 这个接口直接复用 FileManager，而不是调用 CLI，目的是把第一个真实业务接口迁到正式 C++ 服务边界上。
std::string handle_import_project(const HttpRequest& request, const ServerOptions& options) {
    const auto source_path_text = trim(extract_json_string_field(request.body, "sourcePath", true));
    const auto requested_name = trim(extract_json_string_field(request.body, "name", false));
    if (source_path_text.empty()) {
        throw std::invalid_argument("sourcePath is required");
    }

    auto source_path = std::filesystem::path(source_path_text);
    if (!source_path.is_absolute()) {
        source_path = std::filesystem::absolute(source_path);
    }
    const auto raw_name = requested_name.empty() ? source_path.filename().string() : requested_name;
    const auto project_id = sanitize_project_id(raw_name);

    const codefix::FileManager file_manager(std::filesystem::absolute(options.workspace_root));
    const auto layout = file_manager.import_source_tree(source_path, project_id);

    std::ostringstream body;
    body << "{\n";
    body << "  \"id\": \"" << json_escape(project_id) << "\",\n";
    body << "  \"name\": \"" << json_escape(raw_name) << "\",\n";
    body << "  \"sourcePath\": \"" << json_escape(layout.source_dir.string()) << "\",\n";
    body << "  \"workspace\": \"" << json_escape(layout.project_root.string()) << "\"\n";
    body << "}\n";
    return make_http_response(200, "OK", "application/json; charset=utf-8", body.str());
}

// handle_scan_project 扫描已导入项目的 source 目录。
// 这个接口只读取 workspace，不执行构建；这样它能作为第二个迁移接口，验证 HTTP 层复用 ProjectScanner 的方式。
std::string handle_scan_project(const std::string& project_id, const ServerOptions& options) {
    const auto normalized_id = sanitize_project_id(project_id);
    const auto source_dir = std::filesystem::absolute(options.workspace_root / normalized_id / "source");
    if (!std::filesystem::exists(source_dir) || !std::filesystem::is_directory(source_dir)) {
        throw std::invalid_argument("project source does not exist: " + source_dir.string());
    }

    const codefix::ProjectScanner scanner;
    const auto scan = scanner.scan(source_dir);
    return make_http_response(200, "OK", "application/json; charset=utf-8", make_scan_body(scan));
}

// handle_diagnose_project 运行已导入项目的完整诊断闭环。
// 这个接口复用 DiagnosisService 作为业务入口，并把“被诊断项目构建失败”作为 200 响应里的业务状态返回。
std::string handle_diagnose_project(const std::string& project_id, const ServerOptions& options) {
    const auto normalized_id = sanitize_project_id(project_id);
    const auto project_workspace = std::filesystem::absolute(options.workspace_root / normalized_id);
    const auto source_dir = project_workspace / "source";
    if (!std::filesystem::exists(source_dir) || !std::filesystem::is_directory(source_dir)) {
        throw std::invalid_argument("project source does not exist: " + source_dir.string());
    }

    std::filesystem::create_directories(project_workspace);
    std::vector<std::string> progress;
    const codefix::DiagnosisService diagnosis_service;
    const auto result = diagnosis_service.run(
        source_dir,
        project_workspace,
        [&progress](int current, int total, const std::string& message) {
            std::ostringstream line;
            line << '[' << current << '/' << total << "] " << message;
            progress.push_back(line.str());
        });

    return make_http_response(
        200,
        "OK",
        "application/json; charset=utf-8",
        make_diagnosis_body(result, progress, normalized_id));
}

// handle_report_markdown 返回已生成的 diagnosis.md 报告原文。
// 报告生成仍由 DiagnosisService/ReportGenerator 完成，HTTP 层只负责按固定 workspace 约定读取文件并返回 Markdown。
std::string handle_report_markdown(const std::string& project_id, const ServerOptions& options) {
    const auto normalized_id = sanitize_project_id(project_id);
    const auto report_path = std::filesystem::absolute(
        options.workspace_root / normalized_id / "reports" / "diagnosis.md");
    if (!std::filesystem::exists(report_path) || !std::filesystem::is_regular_file(report_path)) {
        return make_http_response(404, "Not Found", "text/plain; charset=utf-8", "diagnosis report not found\n");
    }

    return make_http_response(200, "OK", "text/markdown; charset=utf-8", read_text_file(report_path));
}

// handle_test_flow_project 生成并运行已导入项目的自动测试工程。
// 测试闭环复用 TestGenerator/TestRunner，HTTP 层只负责任务目录定位和响应封装，避免复制 CLI 的测试执行逻辑。
std::string handle_test_flow_project(const std::string& project_id, const ServerOptions& options) {
    const auto normalized_id = sanitize_project_id(project_id);
    const auto project_workspace = std::filesystem::absolute(options.workspace_root / normalized_id);
    const auto source_dir = project_workspace / "source";
    if (!std::filesystem::exists(source_dir) || !std::filesystem::is_directory(source_dir)) {
        throw std::invalid_argument("project source does not exist: " + source_dir.string());
    }

    std::filesystem::create_directories(project_workspace);
    const codefix::TestGenerator test_generator;
    const auto generation = test_generator.generate(source_dir, project_workspace);

    codefix::TestRunResult run;
    if (generation.success) {
        const codefix::TestRunner test_runner;
        run = test_runner.run(generation.test_project_dir, project_workspace);
    }

    return make_http_response(200, "OK", "application/json; charset=utf-8", make_test_flow_body(generation, run));
}

// handle_request 是当前 C++ HTTP 服务的路由入口。
// 当前支持 health、项目导入、项目扫描、项目诊断、报告读取和测试闭环；每个业务接口都分发到独立函数，避免路由层吞掉核心逻辑。
std::string handle_request(const HttpRequest& request, const ServerOptions& options) {
    if (request.method == "OPTIONS") {
        return make_empty_options_response();
    }

    if (request.method == "GET" && request.path == "/api/health") {
        return make_http_response(
            200,
            "OK",
            "application/json; charset=utf-8",
            make_health_body(options));
    }

    const auto parts = split_path(request.path);
    if (request.method == "GET" &&
        parts.size() == 5 &&
        parts[0] == "api" &&
        parts[1] == "projects" &&
        parts[3] == "report" &&
        parts[4] == "markdown") {
        return handle_report_markdown(parts[2], options);
    }

    if (request.method == "POST" && request.path == "/api/projects/import") {
        return handle_import_project(request, options);
    }

    if (request.method == "POST" &&
        parts.size() == 4 &&
        parts[0] == "api" &&
        parts[1] == "projects" &&
        parts[3] == "scan") {
        return handle_scan_project(parts[2], options);
    }

    if (request.method == "POST" &&
        parts.size() == 4 &&
        parts[0] == "api" &&
        parts[1] == "projects" &&
        parts[3] == "diagnose") {
        return handle_diagnose_project(parts[2], options);
    }

    if (request.method == "POST" &&
        parts.size() == 5 &&
        parts[0] == "api" &&
        parts[1] == "projects" &&
        parts[3] == "tests" &&
        parts[4] == "flow") {
        return handle_test_flow_project(parts[2], options);
    }

    return make_json_error(404, "Not Found", "not found");
}

// send_all 确保完整响应写入 socket。
// send 可能只写入部分字节，封装循环可以避免长 JSON 或后续报告文本被截断。
void send_all(int client_fd, const std::string& response) {
    std::size_t sent = 0;
    while (sent < response.size()) {
        const auto written = ::send(client_fd, response.data() + sent, response.size() - sent, 0);
        if (written < 0) {
            throw std::runtime_error(std::string("send failed: ") + std::strerror(errno));
        }
        sent += static_cast<std::size_t>(written);
    }
}

// create_listen_socket 创建并绑定服务 socket。
// 先只使用 IPv4 和阻塞模型，是为了让第 13 阶段聚焦服务边界；并发、任务队列和异步 I/O 留到后续阶段。
int create_listen_socket(const ServerOptions& options) {
    const int server_fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        throw std::runtime_error(std::string("socket failed: ") + std::strerror(errno));
    }

    int reuse = 1;
    if (::setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0) {
        ::close(server_fd);
        throw std::runtime_error(std::string("setsockopt failed: ") + std::strerror(errno));
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(static_cast<uint16_t>(options.port));
    if (::inet_pton(AF_INET, options.host.c_str(), &address.sin_addr) != 1) {
        ::close(server_fd);
        throw std::invalid_argument("host must be an IPv4 address: " + options.host);
    }

    if (::bind(server_fd, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        ::close(server_fd);
        throw std::runtime_error(std::string("bind failed: ") + std::strerror(errno));
    }

    if (::listen(server_fd, 16) < 0) {
        ::close(server_fd);
        throw std::runtime_error(std::string("listen failed: ") + std::strerror(errno));
    }

    return server_fd;
}

// run_server 启动最小 HTTP 循环。
// 当前每次只处理一个连接并立即关闭，结构简单且足够验证正式 C++ 服务骨架。
void run_server(const ServerOptions& options) {
    const int server_fd = create_listen_socket(options);
    std::cout << "CodeFix C++ server listening on http://" << options.host << ':' << options.port << "/api\n";
    std::cout << "workspace_root=" << std::filesystem::absolute(options.workspace_root).lexically_normal().string()
              << '\n';

    while (true) {
        sockaddr_in client_address{};
        socklen_t client_length = sizeof(client_address);
        const int client_fd = ::accept(server_fd, reinterpret_cast<sockaddr*>(&client_address), &client_length);
        if (client_fd < 0) {
            std::cerr << "accept failed: " << std::strerror(errno) << '\n';
            continue;
        }

        try {
            const auto raw_request = read_http_request(client_fd);
            if (raw_request.empty()) {
                ::close(client_fd);
                continue;
            }

            const auto request = parse_http_request(raw_request);
            const auto response = handle_request(request, options);
            send_all(client_fd, response);
        } catch (const std::exception& error) {
            const auto response = make_json_error(400, "Bad Request", error.what());
            try {
                send_all(client_fd, response);
            } catch (const std::exception&) {
            }
        }

        ::close(client_fd);
    }
}

} // namespace

// main 是正式 C++ HTTP 服务的入口。
// 它只负责启动 HTTP 层，后续业务接口应继续复用 codefix_core 中的服务和模型，避免复制 CLI 逻辑。
int main(int argc, char** argv) {
    try {
        const auto options = parse_options(argc, argv);
        run_server(options);
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "codefix_server error: " << error.what() << '\n';
        return 1;
    }
}
