#include "codefix/DiagnosisService.h"
#include "codefix/FileManager.h"
#include "codefix/ProjectScanner.h"
#include "codefix/TestGenerator.h"
#include "codefix/TestRunner.h"
#include "codefix/Version.h"
#include "codefix/Json.h"
#include "codefix/api/CodeFixHttpApplication.h"
#include "codefix/api/DiagnosisApiController.h"
#include "codefix/diagnosis/ModelGateway.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <csignal>
#include <cerrno>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <future>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace {

constexpr std::size_t kMaxConcurrentClients = 32;
volatile std::sig_atomic_t server_running = 1;

using ServerOptions = codefix::api::HttpServerOptions;
using HttpRequest = codefix::api::HttpApplicationRequest;
using HttpResponse = codefix::api::HttpApplicationResponse;

// RuntimeModelBundle 在应用组装根加载模型配置；未配置时保持现有规则诊断和前端功能不变。
class RuntimeModelBundle {
public:
    explicit RuntimeModelBundle(
        const std::optional<std::filesystem::path>& config_path,
        bool enable_primary_gateway,
        bool enable_report_localization_gateway,
        bool enable_agent_planner_gateway) {
        if (!enable_primary_gateway &&
            !enable_report_localization_gateway &&
            !enable_agent_planner_gateway) {
            return;
        }
        if (!config_path.has_value()) {
            throw std::invalid_argument(
                "an enabled model purpose requires --model-config");
        }
        const codefix::diagnosis::ModelRuntimeConfig config =
            codefix::diagnosis::load_model_runtime_config(*config_path);
        if (enable_primary_gateway) {
            gateway_ = codefix::diagnosis::make_model_gateway(config);
        }
        if (enable_report_localization_gateway) {
            // 报告翻译使用独立 Gateway 实例，使其预算窗口和熔断状态不消耗正式 RCA 的治理额度。
            report_localization_gateway_ =
                codefix::diagnosis::make_model_gateway(config);
        }
        if (enable_agent_planner_gateway) {
            // Planner 使用独立 Gateway，避免与 RCA/翻译共享并发、预算窗口和熔断状态。
            agent_planner_gateway_ =
                codefix::diagnosis::make_model_gateway(config);
        }
    }

    bool configured() const noexcept {
        return gateway_ != nullptr || report_localization_gateway_ != nullptr ||
               agent_planner_gateway_ != nullptr;
    }

    codefix::diagnosis::OpenAiCompatibleModelGateway* gateway()
        const noexcept {
        return gateway_.get();
    }

    codefix::diagnosis::OpenAiCompatibleModelGateway*
    report_localization_gateway() const noexcept {
        return report_localization_gateway_.get();
    }

    codefix::diagnosis::OpenAiCompatibleModelGateway*
    agent_planner_gateway() const noexcept {
        return agent_planner_gateway_.get();
    }

    codefix::diagnosis::ModelGatewayStatus status() const {
        if (gateway_ != nullptr) return gateway_->status();
        if (agent_planner_gateway_ != nullptr) {
            return agent_planner_gateway_->status();
        }
        return report_localization_gateway_ == nullptr
                   ? codefix::diagnosis::ModelGatewayStatus{}
                   : report_localization_gateway_->status();
    }

private:
    std::unique_ptr<codefix::diagnosis::OpenAiCompatibleModelGateway>
        gateway_;
    std::unique_ptr<codefix::diagnosis::OpenAiCompatibleModelGateway>
        report_localization_gateway_;
    std::unique_ptr<codefix::diagnosis::OpenAiCompatibleModelGateway>
        agent_planner_gateway_;
};

class PayloadTooLargeError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

void request_server_stop(int) {
    server_running = 0;
}

// print_usage 输出 codefix_server 的启动参数。
// 把帮助文本独立出来，是为了让 main 保持“解析参数 -> 启动服务”的清晰结构，后续参数增多时不污染服务逻辑。
void print_usage(const char* program) {
    std::cerr << "Usage:\n"
              << "  " << program << " [--host 127.0.0.1] [--port 8765] "
              << "[--threads 4] [--max-request-body-bytes 16777216] "
              << "[--idle-timeout-seconds 30] [--sse-wait-ms 1000] "
              << "[--max-sse-waiters 32] "
              << "[--workspace-root workspace/projects] "
              << "[--import-root /srv/codefix/import] "
              << "[--diagnosis-workspace-root workspace/diagnosis/tasks] "
              << "[--knowledge-root knowledge] "
              << "[--frontend-root frontend] "
              << "[--mcp-config config/mcp-stdio.json] "
              << "[--enable-fixture-tools] "
              << "[--knowledge-config config/knowledge-runtime.json] "
              << "[--model-config config/model-runtime.json] "
              << "[--enable-model-assisted-rca] "
              << "[--enable-model-shadow-rca] "
              << "[--enable-model-report-localization] "
              << "[--enable-model-canary-api] "
              << "[--agent-planner-mode rule-only|shadow|primary-with-rule-fallback] "
              << "[--agent-planner-max-calls-per-task 3] "
              << "[--agent-planner-max-budget-units-per-task 100000] "
              << "[--approve-model-primary-planner] "
              << "[--diagnosis-runtime-config config/diagnosis-runtime.json] "
              << "[--gateway-config config/api-gateway.json] "
              << "[--internal-service-token-env CODEFIX_PLATFORM_INTERNAL_TOKEN]\n\n"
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

std::size_t parse_size_arg(
    const std::string& text,
    const std::string& name) {
    try {
        const auto value = std::stoull(text);
        if (value == 0) {
            throw std::out_of_range(name);
        }
        return static_cast<std::size_t>(value);
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid " + name + ": " + text);
    }
}

bool valid_environment_name(std::string_view value) {
    if (value.empty() || value.size() > 128 ||
        !(std::isalpha(static_cast<unsigned char>(value.front())) ||
          value.front() == '_')) {
        return false;
    }
    return std::all_of(
        value.begin() + 1,
        value.end(),
        [](unsigned char character) {
            return std::isalnum(character) || character == '_';
        });
}

// parse_options 解析 C++ HTTP 服务和两类任务工作区配置。
// CodeBuild 与通用诊断使用独立根目录，避免两个 API 族共享隐式文件布局。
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
        } else if (arg == "--threads" && i + 1 < argc) {
            options.thread_count =
                parse_size_arg(argv[++i], "threads");
        } else if (arg == "--max-request-body-bytes" &&
                   i + 1 < argc) {
            options.max_request_body_bytes = parse_size_arg(
                argv[++i],
                "max-request-body-bytes");
        } else if (arg == "--idle-timeout-seconds" &&
                   i + 1 < argc) {
            options.idle_timeout_seconds = parse_size_arg(
                argv[++i],
                "idle-timeout-seconds");
        } else if (arg == "--sse-wait-ms" && i + 1 < argc) {
            options.sse_wait_ms = parse_size_arg(
                argv[++i],
                "sse-wait-ms");
        } else if (arg == "--max-sse-waiters" &&
                   i + 1 < argc) {
            options.max_sse_waiters = parse_size_arg(
                argv[++i],
                "max-sse-waiters");
        } else if (arg == "--workspace-root" && i + 1 < argc) {
            options.workspace_root = argv[++i];
        } else if (arg == "--import-root" && i + 1 < argc) {
            options.import_root = argv[++i];
        } else if (arg == "--diagnosis-workspace-root" &&
                   i + 1 < argc) {
            options.diagnosis_workspace_root = argv[++i];
        } else if (arg == "--knowledge-root" &&
                   i + 1 < argc) {
            options.knowledge_root = argv[++i];
        } else if (arg == "--frontend-root" &&
                   i + 1 < argc) {
            options.frontend_root = argv[++i];
        } else if (arg == "--mcp-config" &&
                   i + 1 < argc) {
            options.mcp_config_path = argv[++i];
        } else if (arg == "--enable-fixture-tools") {
            options.enable_fixture_tools = true;
        } else if (arg == "--knowledge-config" &&
                   i + 1 < argc) {
            options.knowledge_config_path = argv[++i];
        } else if (arg == "--model-config" &&
                   i + 1 < argc) {
            options.model_config_path = argv[++i];
        } else if (arg == "--enable-model-assisted-rca") {
            options.enable_model_assisted_rca = true;
        } else if (arg == "--enable-model-shadow-rca") {
            options.enable_model_shadow_rca = true;
        } else if (arg == "--enable-model-report-localization") {
            options.enable_model_report_localization = true;
        } else if (arg == "--enable-model-canary-api") {
            options.enable_model_canary_api = true;
        } else if (arg == "--agent-planner-mode" && i + 1 < argc) {
            std::string mode_error;
            if (!codefix::diagnosis::parse_agent_planner_mode(
                    argv[++i], &options.agent_planner_policy.mode,
                    &mode_error)) {
                throw std::invalid_argument(mode_error);
            }
        } else if (arg == "--agent-planner-max-calls-per-task" &&
                   i + 1 < argc) {
            const std::size_t value = parse_size_arg(
                argv[++i], "agent-planner-max-calls-per-task");
            if (value > std::numeric_limits<std::uint32_t>::max()) {
                throw std::invalid_argument(
                    "agent planner call limit is out of range");
            }
            options.agent_planner_policy.max_model_calls_per_task =
                static_cast<std::uint32_t>(value);
        } else if (arg == "--agent-planner-max-budget-units-per-task" &&
                   i + 1 < argc) {
            options.agent_planner_policy
                .max_estimated_budget_units_per_task = parse_size_arg(
                    argv[++i],
                    "agent-planner-max-budget-units-per-task");
        } else if (arg == "--approve-model-primary-planner") {
            options.agent_planner_policy.primary_approved = true;
        } else if (arg == "--diagnosis-runtime-config" &&
                   i + 1 < argc) {
            options.diagnosis_runtime_config_path = argv[++i];
        } else if (arg == "--gateway-config" &&
                   i + 1 < argc) {
            options.gateway_config_path = argv[++i];
        } else if (arg == "--internal-service-token-env" &&
                   i + 1 < argc) {
            const std::string environment = argv[++i];
            if (!valid_environment_name(environment)) {
                throw std::invalid_argument(
                    "invalid internal service token environment name");
            }
            options.internal_service_token_environment = environment;
        } else {
            throw std::invalid_argument("unknown or incomplete option: " + arg);
        }
    }
    if (options.enable_model_assisted_rca &&
        options.enable_model_shadow_rca) {
        throw std::invalid_argument(
            "model-assisted and model-shadow RCA modes are mutually exclusive");
    }
    if (options.enable_model_assisted_rca &&
        !options.model_config_path.has_value()) {
        throw std::invalid_argument(
            "model-assisted RCA requires --model-config");
    }
    if (options.enable_model_shadow_rca &&
        !options.model_config_path.has_value()) {
        throw std::invalid_argument(
            "model-shadow RCA requires --model-config");
    }
    if (options.enable_model_report_localization &&
        !options.model_config_path.has_value()) {
        throw std::invalid_argument(
            "model report localization requires --model-config");
    }
    if (options.enable_model_canary_api &&
        !options.model_config_path.has_value()) {
        throw std::invalid_argument(
            "model canary API requires --model-config");
    }
    const bool model_planner_enabled =
        options.agent_planner_policy.mode !=
        codefix::diagnosis::AgentPlannerMode::RuleOnly;
    if (model_planner_enabled && !options.model_config_path.has_value()) {
        throw std::invalid_argument(
            "enabled Agent Planner requires --model-config");
    }
    if (model_planner_enabled &&
        (options.agent_planner_policy.max_model_calls_per_task == 0 ||
         options.agent_planner_policy
                 .max_estimated_budget_units_per_task == 0)) {
        throw std::invalid_argument(
            "enabled Agent Planner requires positive per-task budgets");
    }
    if (options.agent_planner_policy.mode ==
            codefix::diagnosis::AgentPlannerMode::PrimaryWithRuleFallback &&
        !options.agent_planner_policy.primary_approved) {
        throw std::invalid_argument(
            "model-primary Agent Planner requires explicit approval");
    }
    if (options.agent_planner_policy.primary_approved &&
        options.agent_planner_policy.mode !=
            codefix::diagnosis::AgentPlannerMode::PrimaryWithRuleFallback) {
        throw std::invalid_argument(
            "model-primary approval is only valid for primary planner mode");
    }
    if (options.internal_service_token_environment.has_value() &&
        options.host != "127.0.0.1") {
        throw std::invalid_argument(
            "Stage 79 internal control API requires --host 127.0.0.1");
    }
    const bool loopback = options.host == "127.0.0.1" ||
                          options.host == "::1" ||
                          options.host == "localhost";
    if (!loopback && !options.gateway_config_path.has_value()) {
        throw std::invalid_argument(
            "non-loopback listening requires --gateway-config");
    }
    if (!loopback && options.enable_fixture_tools) {
        throw std::invalid_argument(
            "fixture tools are restricted to loopback listeners");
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

// sanitize_project_id 复用 FileManager 的拒绝式 allowlist，避免不同输入映射到同一项目目录。
std::string sanitize_project_id(const std::string& value) {
    if (!codefix::FileManager::is_safe_project_id(value)) {
        throw std::invalid_argument(
            "project id must use 1-128 ASCII letters, digits, '-' or '_'");
    }
    return value;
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
HttpResponse make_http_response(int status_code,
                                const std::string& reason,
                                const std::string& content_type,
                                const std::string& body) {
    return HttpResponse{
        status_code,
        reason,
        content_type,
        body,
        {}};
}

std::string serialize_http_response(
    const HttpResponse& application_response) {
    std::ostringstream response;
    response << "HTTP/1.1 " << application_response.status_code
             << ' ' << application_response.reason << "\r\n";
    if (!application_response.content_type.empty()) {
        response << "Content-Type: "
                 << application_response.content_type << "\r\n";
    }
    response << "Content-Length: "
             << application_response.body.size() << "\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Access-Control-Allow-Methods: GET, POST, OPTIONS\r\n";
    response << "Access-Control-Allow-Headers: Authorization, Content-Type, Last-Event-ID\r\n";
    for (const auto& header : application_response.headers) {
        response << header.first << ": " << header.second << "\r\n";
    }
    response << "Connection: close\r\n";
    response << "\r\n";
    response << application_response.body;
    return response.str();
}

// make_empty_options_response 返回浏览器 CORS 预检响应。
// 前端从 file:// 或静态页面访问本地服务时可能触发 OPTIONS，先支持它能避免后续调试被跨域问题阻塞。
HttpResponse make_empty_options_response() {
    return make_http_response(
        204,
        "No Content",
        "",
        "");
}

// make_json_error 生成统一错误响应。
// 即使当前只实现 health，错误也保持 JSON 格式，方便前端 api.js 用同一种方式显示失败信息。
HttpResponse make_json_error(int status_code, const std::string& reason, const std::string& message) {
    const std::string body = "{\n  \"error\": \"" + json_escape(message) + "\"\n}\n";
    return make_http_response(status_code, reason, "application/json; charset=utf-8", body);
}

std::string reason_phrase(int status_code) {
    switch (status_code) {
    case 200:
        return "OK";
    case 201:
        return "Created";
    case 202:
        return "Accepted";
    case 400:
        return "Bad Request";
    case 401:
        return "Unauthorized";
    case 403:
        return "Forbidden";
    case 404:
        return "Not Found";
    case 405:
        return "Method Not Allowed";
    case 409:
        return "Conflict";
    case 413:
        return "Payload Too Large";
    case 429:
        return "Too Many Requests";
    case 503:
        return "Service Unavailable";
    default:
        return "Internal Server Error";
    }
}

// make_diagnosis_api_response 把独立适配层 DTO 转换成当前 socket 服务响应。
// 未来迁移 Drogon 时只替换这一层，DiagnosisApiController 和核心编排链保持不变。
HttpResponse make_diagnosis_api_response(
    const codefix::api::DiagnosisApiResponse& response) {
    return make_http_response(
        response.status_code,
        reason_phrase(response.status_code),
        response.content_type,
        response.body);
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
std::string make_health_body(
    const ServerOptions& options,
    const codefix::api::DiagnosisMcpRuntimeStatus& mcp,
    const codefix::api::DiagnosisKnowledgeRuntimeStatus& knowledge,
    const codefix::api::DiagnosisStorageRuntimeStatus& storage,
    const codefix::api::DiagnosisExecutionSlotRuntimeStatus& execution_slots,
    const codefix::api::DiagnosisEventNotificationRuntimeStatus& notification,
    const codefix::api::DiagnosisStreamsRuntimeStatus& streams,
    const codefix::api::ApiGatewayRuntimeStatus& gateway,
    bool model_configured,
    const codefix::diagnosis::ModelGatewayStatus& model,
    const codefix::api::DiagnosisModelShadowRuntimeStatus& shadow) {
    const auto workspace_root = std::filesystem::absolute(options.workspace_root).lexically_normal();
    const auto diagnosis_workspace_root =
        std::filesystem::absolute(
            options.diagnosis_workspace_root)
            .lexically_normal();
    const auto knowledge_root =
        std::filesystem::absolute(
            options.knowledge_root)
            .lexically_normal();
    const auto frontend_root =
        std::filesystem::absolute(
            options.frontend_root)
            .lexically_normal();
    std::ostringstream body;
    body << "{\n";
    body << "  \"status\": \"ok\",\n";
    body << "  \"service\": \"codefix_server\",\n";
    body << "  \"version\": \"" << codefix::kVersion << "\",\n";
    body << "  \"codefix_bin\": \"in-process:codefix_core\",\n";
    body << "  \"codefix_bin_exists\": true,\n";
    body << "  \"workspace_root\": \"" << json_escape(workspace_root.string()) << "\",\n";
    body << "  \"diagnosis_workspace_root\": \""
         << json_escape(diagnosis_workspace_root.string())
         << "\",\n";
    body << "  \"knowledge_root\": \""
         << json_escape(knowledge_root.string())
         << "\",\n";
    body << "  \"mcp_configured\": "
         << (options.mcp_config_path.has_value() ? "true" : "false")
         << ",\n";
    body << "  \"model_runtime\": {\n";
    body << "    \"configured\": "
         << (model_configured ? "true" : "false") << ",\n";
    body << "    \"credential_available\": "
         << (model.credential_available ? "true" : "false") << ",\n";
    body << "    \"provider\": \""
         << json_escape(model.provider) << "\",\n";
    body << "    \"model\": \""
         << json_escape(model.model) << "\",\n";
    body << "    \"requests\": " << model.requests << ",\n";
    body << "    \"succeeded\": " << model.succeeded << ",\n";
    body << "    \"failed\": " << model.failed << ",\n";
    body << "    \"structured_requests\": "
         << model.structured_requests << ",\n";
    body << "    \"governance_enabled\": "
         << (model.governance_enabled ? "true" : "false") << ",\n";
    body << "    \"deployment_id\": \""
         << json_escape(model.deployment_id) << "\",\n";
    body << "    \"active_requests\": " << model.active_requests << ",\n";
    body << "    \"admission_rejections\": "
         << model.admission_rejections << ",\n";
    body << "    \"budget_rejections\": "
         << model.budget_rejections << ",\n";
    body << "    \"redacted_values\": "
         << model.redacted_values << ",\n";
    body << "    \"filtered_instructions\": "
         << model.filtered_instructions << ",\n";
    body << "    \"estimated_tokens_reserved\": "
         << model.estimated_tokens_reserved << ",\n";
    body << "    \"budget_requests_remaining\": "
         << model.budget_requests_remaining << ",\n";
    body << "    \"budget_tokens_remaining\": "
         << model.budget_tokens_remaining << ",\n";
    body << "    \"circuit_open\": "
         << (model.circuit_open ? "true" : "false") << ",\n";
    body << "    \"circuit_open_rejections\": "
         << model.circuit_open_rejections << ",\n";
    body << "    \"circuit_openings\": "
         << model.circuit_openings << "\n";
    body << "  },\n";
    body << "  \"model_shadow_rca\": {\n";
    body << "    \"enabled\": " << (shadow.enabled ? "true" : "false") << ",\n";
    body << "    \"observations\": " << shadow.observations << ",\n";
    body << "    \"provider_successes\": " << shadow.provider_successes << ",\n";
    body << "    \"abstentions\": " << shadow.abstentions << ",\n";
    body << "    \"invalid_evidence\": " << shadow.invalid_evidence << ",\n";
    body << "    \"invalid_contracts\": " << shadow.invalid_contracts << ",\n";
    body << "    \"disagreements\": " << shadow.disagreements << ",\n";
    body << "    \"persistence_failures\": " << shadow.persistence_failures << ",\n";
    body << "    \"latency_ms_total\": " << shadow.latency_ms_total << ",\n";
    body << "    \"latency_ms_max\": " << shadow.latency_ms_max << ",\n";
    body << "    \"estimated_budget_units\": "
         << shadow.estimated_budget_units << "\n";
    body << "  },\n";
    body << "  \"knowledge_runtime\": {\n";
    body << "    \"configured\": "
         << (knowledge.configured ? "true" : "false") << ",\n";
    body << "    \"degraded\": "
         << (knowledge.degraded ? "true" : "false") << ",\n";
    body << "    \"vector_available\": "
         << (knowledge.vector_available ? "true" : "false") << ",\n";
    body << "    \"embedding_provider\": \""
         << json_escape(knowledge.embedding_provider) << "\",\n";
    body << "    \"embedding_model\": \""
         << json_escape(knowledge.embedding_model) << "\",\n";
    body << "    \"dimensions\": " << knowledge.dimensions << ",\n";
    body << "    \"vector_backend\": \""
         << json_escape(knowledge.vector_backend) << "\",\n";
    body << "    \"indexed_chunks\": "
         << knowledge.indexed_chunks << ",\n";
    body << "    \"generation\": " << knowledge.generation << ",\n";
    body << "    \"last_index_upserted\": "
         << knowledge.last_index_upserted << ",\n";
    body << "    \"last_index_deleted\": "
         << knowledge.last_index_deleted << ",\n";
    body << "    \"last_index_unchanged\": "
         << knowledge.last_index_unchanged << ",\n";
    body << "    \"remote_requests\": "
         << knowledge.remote_requests << ",\n";
    body << "    \"remote_failures\": "
         << knowledge.remote_failures << ",\n";
    body << "    \"vector_search_requests\": "
         << knowledge.vector_search_requests << ",\n";
    body << "    \"vector_search_failures\": "
         << knowledge.vector_search_failures << ",\n";
    body << "    \"publication_attempts\": "
         << knowledge.publication_attempts << ",\n";
    body << "    \"publication_failures\": "
         << knowledge.publication_failures << ",\n";
    body << "    \"alias_cutovers\": "
         << knowledge.alias_cutovers << ",\n";
    body << "    \"vector_attempts\": "
         << knowledge.vector_attempts << ",\n";
    body << "    \"bm25_fallbacks\": "
         << knowledge.bm25_fallbacks << ",\n";
    body << "    \"reranker_configured\": "
         << (knowledge.reranker_configured ? "true" : "false") << ",\n";
    body << "    \"reranker_enabled\": "
         << (knowledge.reranker_enabled ? "true" : "false") << ",\n";
    body << "    \"reranker_provider\": \""
         << json_escape(knowledge.reranker_provider) << "\",\n";
    body << "    \"reranker_attempts\": "
         << knowledge.reranker_attempts << ",\n";
    body << "    \"reranker_successes\": "
         << knowledge.reranker_successes << ",\n";
    body << "    \"reranker_fallbacks\": "
         << knowledge.reranker_fallbacks << ",\n";
    body << "    \"reranker_invalid_responses\": "
         << knowledge.reranker_invalid_responses << ",\n";
    body << "    \"reranker_latency_ms_total\": "
         << knowledge.reranker_latency_ms_total << ",\n";
    body << "    \"reranker_batches\": "
         << knowledge.reranker_batches << ",\n";
    body << "    \"reranker_remote_requests\": "
         << knowledge.reranker_remote_requests << ",\n";
    body << "    \"reranker_remote_failures\": "
         << knowledge.reranker_remote_failures << ",\n";
    body << "    \"reranker_retries\": "
         << knowledge.reranker_retries << ",\n";
    body << "    \"reranker_timeouts\": "
         << knowledge.reranker_timeouts << ",\n";
    body << "    \"corpus_fingerprint\": \""
         << json_escape(knowledge.corpus_fingerprint) << "\",\n";
    body << "    \"error_category\": \""
         << json_escape(knowledge.error_category) << "\"\n";
    body << "  },\n";
    body << "  \"diagnosis_runtime\": {\n";
    body << "    \"configured\": "
         << (storage.configured ? "true" : "false") << ",\n";
    body << "    \"available\": "
         << (storage.available ? "true" : "false") << ",\n";
    body << "    \"backend\": \""
         << json_escape(storage.backend) << "\",\n";
    body << "    \"schema_version\": "
         << storage.schema_version << ",\n";
    body << "    \"queue_capacity\": "
         << storage.queue_capacity << ",\n";
    body << "    \"lease_ms\": " << storage.lease_ms << ",\n";
    body << "    \"heartbeat_ms\": "
         << storage.heartbeat_ms << ",\n";
    body << "    \"max_attempts\": "
         << storage.max_attempts << "\n";
    body << "  },\n";
    body << "  \"execution_slot_runtime\": {\n";
    body << "    \"configured\": "
         << (execution_slots.configured ? "true" : "false") << ",\n";
    body << "    \"available\": "
         << (execution_slots.available ? "true" : "false") << ",\n";
    body << "    \"capacity\": " << execution_slots.capacity << ",\n";
    body << "    \"active\": " << execution_slots.active << ",\n";
    body << "    \"waiting\": "
         << (execution_slots.waiting ? "true" : "false") << ",\n";
    body << "    \"executing\": "
         << (execution_slots.executing ? "true" : "false") << ",\n";
    body << "    \"acquisitions\": " << execution_slots.acquisitions << ",\n";
    body << "    \"renewals\": " << execution_slots.renewals << ",\n";
    body << "    \"renewal_failures\": "
         << execution_slots.renewal_failures << ",\n";
    body << "    \"releases\": " << execution_slots.releases << ",\n";
    body << "    \"saturation_rejections\": "
         << execution_slots.saturation_rejections << ",\n";
    body << "    \"fencing_rejections\": "
         << execution_slots.fencing_rejections << ",\n";
    body << "    \"wait_events\": " << execution_slots.wait_events << ",\n";
    body << "    \"wait_ms_total\": "
         << execution_slots.wait_ms_total << ",\n";
    body << "    \"slot_lease_losses\": "
         << execution_slots.slot_lease_losses << ",\n";
    body << "    \"task_lease_losses\": "
         << execution_slots.task_lease_losses << "\n";
    body << "  },\n";
    body << "  \"event_notification_runtime\": {\n";
    body << "    \"configured\": "
         << (notification.configured ? "true" : "false") << ",\n";
    body << "    \"available\": "
         << (notification.available ? "true" : "false") << ",\n";
    body << "    \"connected\": "
         << (notification.connected ? "true" : "false") << ",\n";
    body << "    \"publisher_connected\": "
         << (notification.publisher_connected ? "true" : "false")
         << ",\n";
    body << "    \"secure_transport\": "
         << (notification.secure_transport ? "true" : "false")
         << ",\n";
    body << "    \"provider\": \""
         << json_escape(notification.provider) << "\",\n";
    body << "    \"received\": " << notification.received << ",\n";
    body << "    \"wakeups\": " << notification.wakeups << ",\n";
    body << "    \"reconnects\": " << notification.reconnects << ",\n";
    body << "    \"failures\": " << notification.failures << ",\n";
    body << "    \"invalid_notifications\": "
         << notification.invalid_notifications << ",\n";
    body << "    \"published\": "
         << notification.published << ",\n";
    body << "    \"publish_failures\": "
         << notification.publish_failures << ",\n";
    body << "    \"endpoint_count\": "
         << notification.endpoint_count << ",\n";
    body << "    \"active_endpoint_index\": "
         << notification.active_endpoint_index << ",\n";
    body << "    \"publisher_active_endpoint_index\": "
         << notification.publisher_active_endpoint_index << ",\n";
    body << "    \"endpoint_switches\": "
         << notification.endpoint_switches << ",\n";
    body << "    \"publisher_endpoint_switches\": "
         << notification.publisher_endpoint_switches << ",\n";
    body << "    \"connection_attempts\": "
         << notification.connection_attempts << ",\n";
    body << "    \"publisher_connection_attempts\": "
         << notification.publisher_connection_attempts << ",\n";
    body << "    \"publisher_retry_suppressed\": "
         << notification.publisher_retry_suppressed << ",\n";
    body << "    \"retry_delay_ms\": "
         << notification.retry_delay_ms << ",\n";
    body << "    \"publisher_retry_delay_ms\": "
         << notification.publisher_retry_delay_ms << "\n";
    body << "  },\n";
    body << "  \"redis_streams_runtime\": {\n";
    body << "    \"configured\": "
         << (streams.configured ? "true" : "false") << ",\n";
    body << "    \"available\": "
         << (streams.available ? "true" : "false") << ",\n";
    body << "    \"connected\": "
         << (streams.connected ? "true" : "false") << ",\n";
    body << "    \"secure_transport\": "
         << (streams.secure_transport ? "true" : "false") << ",\n";
    body << "    \"provider\": \""
         << json_escape(streams.provider) << "\",\n";
    body << "    \"admission_policy\": \""
         << json_escape(streams.admission_policy) << "\",\n";
    body << "    \"relayed_commands\": "
         << streams.relayed_commands << ",\n";
    body << "    \"relayed_events\": "
         << streams.relayed_events << ",\n";
    body << "    \"relayed_dead_letters\": "
         << streams.relayed_dead_letters << ",\n";
    body << "    \"relay_failures\": "
         << streams.relay_failures << ",\n";
    body << "    \"consumed\": " << streams.consumed << ",\n";
    body << "    \"reclaimed\": " << streams.reclaimed << ",\n";
    body << "    \"acknowledged\": "
         << streams.acknowledged << ",\n";
    body << "    \"duplicate_terminal\": "
         << streams.duplicate_terminal << ",\n";
    body << "    \"invalid_messages\": "
         << streams.invalid_messages << ",\n";
    body << "    \"pending_receipts\": "
         << streams.pending_receipts << "\n";
    body << "  },\n";
    body << "  \"gateway_runtime\": {\n";
    body << "    \"configured\": "
         << (gateway.configured ? "true" : "false") << ",\n";
    body << "    \"available\": "
         << (gateway.available ? "true" : "false") << ",\n";
    body << "    \"audit_available\": "
         << (gateway.audit_available ? "true" : "false") << ",\n";
    body << "    \"authentication_available\": "
         << (gateway.authentication_available ? "true" : "false")
         << ",\n";
    body << "    \"revocation_available\": "
         << (gateway.revocation_available ? "true" : "false")
         << ",\n";
    body << "    \"rate_limiter_available\": "
         << (gateway.rate_limiter_available ? "true" : "false")
         << ",\n";
    body << "    \"jwks_stale\": "
         << (gateway.jwks_stale ? "true" : "false") << ",\n";
    body << "    \"jwks_refresh_in_progress\": "
         << (gateway.jwks_refresh_in_progress ? "true" : "false")
         << ",\n";
    body << "    \"authentication_provider\": \""
         << json_escape(gateway.authentication_provider) << "\",\n";
    body << "    \"revocation_provider\": \""
         << json_escape(gateway.revocation_provider) << "\",\n";
    body << "    \"rate_limiter_provider\": \""
         << json_escape(gateway.rate_limiter_provider) << "\",\n";
    body << "    \"principal_count\": "
         << gateway.principal_count << ",\n";
    body << "    \"jwks_key_count\": "
         << gateway.jwks_key_count << ",\n";
    body << "    \"shared_state_active_operations\": "
         << gateway.shared_state_active_operations << ",\n";
    body << "    \"jwks_refreshes\": "
         << gateway.jwks_refreshes << ",\n";
    body << "    \"jwks_refresh_failures\": "
         << gateway.jwks_refresh_failures << ",\n";
    body << "    \"oidc_discovery_refreshes\": "
         << gateway.oidc_discovery_refreshes << ",\n";
    body << "    \"oidc_discovery_refresh_failures\": "
         << gateway.oidc_discovery_refresh_failures << ",\n";
    body << "    \"jwks_uri_changes\": "
         << gateway.jwks_uri_changes << ",\n";
    body << "    \"unknown_kid_refreshes\": "
         << gateway.unknown_kid_refreshes << ",\n";
    body << "    \"unknown_kid_refresh_suppressed\": "
         << gateway.unknown_kid_refresh_suppressed << ",\n";
    body << "    \"jwks_expires_in_seconds\": "
         << gateway.jwks_expires_in_seconds << ",\n";
    body << "    \"shared_state_admission_rejections\": "
         << gateway.shared_state_admission_rejections << ",\n";
    body << "    \"shared_state_failures\": "
         << gateway.shared_state_failures << ",\n";
    body << "    \"rate_window_ms\": "
         << gateway.rate_window_ms << ",\n";
    body << "    \"global_request_limit\": "
         << gateway.global_request_limit << ",\n";
    body << "    \"per_principal_request_limit\": "
         << gateway.per_principal_request_limit << ",\n";
    body << "    \"requests\": " << gateway.requests << ",\n";
    body << "    \"allowed\": " << gateway.allowed << ",\n";
    body << "    \"authentication_denied\": "
         << gateway.authentication_denied << ",\n";
    body << "    \"revoked_denied\": "
         << gateway.revoked_denied << ",\n";
    body << "    \"authentication_backend_failures\": "
         << gateway.authentication_backend_failures << ",\n";
    body << "    \"authorization_denied\": "
         << gateway.authorization_denied << ",\n";
    body << "    \"rate_limited\": "
         << gateway.rate_limited << ",\n";
    body << "    \"rate_limit_backend_failures\": "
         << gateway.rate_limit_backend_failures << ",\n";
    body << "    \"audit_failures\": "
         << gateway.audit_failures << ",\n";
    body << "    \"trusted_proxy_requests\": "
         << gateway.trusted_proxy_requests << "\n";
    body << "  },\n";
    body << "  \"mcp_runtime\": {\n";
    body << "    \"configured\": "
         << (mcp.configured ? "true" : "false") << ",\n";
    body << "    \"transport\": \""
         << json_escape(mcp.transport) << "\",\n";
    body << "    \"bridge_mode\": \""
         << (mcp.persistent_mode ? "persistent" : "one_shot")
         << "\",\n";
    body << "    \"connected\": "
         << (mcp.connected ? "true" : "false") << ",\n";
    body << "    \"circuit_open\": "
         << (mcp.circuit_open ? "true" : "false") << ",\n";
    body << "    \"bridge_starts\": " << mcp.bridge_starts << ",\n";
    body << "    \"bridge_restarts\": " << mcp.bridge_restarts << ",\n";
    body << "    \"requests\": " << mcp.requests << ",\n";
    body << "    \"completed_requests\": "
         << mcp.completed_requests << ",\n";
    body << "    \"terminal_transport_failures\": "
         << mcp.terminal_transport_failures << ",\n";
    body << "    \"transport_failures\": "
         << mcp.transport_failures << ",\n";
    body << "    \"timeouts\": " << mcp.timeouts << ",\n";
    body << "    \"retry_attempts\": "
         << mcp.retry_attempts << ",\n";
    body << "    \"circuit_open_rejections\": "
         << mcp.circuit_open_rejections << ",\n";
    body << "    \"admission_wait_ms\": "
         << mcp.admission_wait_ms << ",\n";
    body << "    \"admission_wait_timeouts\": "
         << mcp.admission_wait_timeouts << ",\n";
    body << "    \"waiting_requests\": "
         << mcp.waiting_requests << ",\n";
    body << "    \"active_requests\": "
         << mcp.active_requests << ",\n";
    body << "    \"refresh_attempts\": "
         << mcp.refresh_attempts << ",\n";
    body << "    \"successful_refreshes\": "
         << mcp.successful_refreshes << ",\n";
    body << "    \"registry_generation\": "
         << mcp.registry_generation << ",\n";
    body << "    \"published_tools\": "
         << mcp.published_tools << "\n";
    body << "  },\n";
    body << "  \"frontend_root\": \""
         << json_escape(frontend_root.string())
         << "\"\n";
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

bool path_is_within(
    const std::filesystem::path& candidate,
    const std::filesystem::path& root) {
    std::error_code error;
    const auto relative =
        std::filesystem::relative(candidate, root, error);
    if (error || relative.empty()) {
        return !error && candidate == root;
    }
    return !relative.is_absolute() &&
           *relative.begin() != "..";
}

// handle_frontend_asset 只托管工作台白名单资源，避免把 frontend_root 变成通用文件服务器。
// 路径在读取前完成 canonical、符号链接、普通文件和大小检查。
std::optional<HttpResponse> handle_frontend_asset(
    const HttpRequest& request,
    const ServerOptions& options) {
    static const std::map<
        std::string,
        std::pair<std::string, std::string>> assets = {
        {"/", {"index.html", "text/html; charset=utf-8"}},
        {"/index.html", {"index.html", "text/html; charset=utf-8"}},
        {"/styles.css", {"styles.css", "text/css; charset=utf-8"}},
        {"/app.js", {"app.js", "text/javascript; charset=utf-8"}},
        {"/api.js", {"api.js", "text/javascript; charset=utf-8"}},
        {"/mock-data.js", {"mock-data.js", "text/javascript; charset=utf-8"}},
        {"/vendor/vue.global.js", {"vendor/vue.global.js", "text/javascript; charset=utf-8"}},
        {"/vendor/markdown-it.min.js", {"vendor/markdown-it.min.js", "text/javascript; charset=utf-8"}},
        {"/vendor/markdown-it.umd.min.js.map", {"vendor/markdown-it.umd.min.js.map", "application/json; charset=utf-8"}},
    };
    const auto asset = assets.find(request.path);
    if (asset == assets.end()) {
        return std::nullopt;
    }
    if (request.method != "GET") {
        return make_json_error(
            405,
            "Method Not Allowed",
            "method not allowed");
    }

    std::error_code error;
    const auto root = std::filesystem::weakly_canonical(
        options.frontend_root,
        error);
    const auto requested =
        root / asset->second.first;
    if (error ||
        std::filesystem::is_symlink(requested, error)) {
        return make_json_error(
            404,
            "Not Found",
            "frontend asset not found");
    }
    const auto candidate =
        std::filesystem::weakly_canonical(requested, error);
    const auto size =
        std::filesystem::file_size(candidate, error);
    if (error ||
        !path_is_within(candidate, root) ||
        !std::filesystem::is_regular_file(candidate, error) ||
        error || size > 2 * 1024 * 1024) {
        return make_json_error(
            404,
            "Not Found",
            "frontend asset not found");
    }
    return make_http_response(
        200,
        "OK",
        asset->second.second,
        read_text_file(candidate));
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
    std::string version;
    input >> request.method >> request.path >> version;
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
std::string read_http_request(
    int client_fd,
    std::size_t max_request_body_bytes) {
    std::string raw_request;
    char buffer[4096]{};

    while (raw_request.find("\r\n\r\n") == std::string::npos) {
        const auto bytes_read = ::recv(client_fd, buffer, sizeof(buffer), 0);
        if (bytes_read <= 0) {
            return raw_request;
        }
        raw_request.append(buffer, static_cast<std::size_t>(bytes_read));
        if (raw_request.size() > 64 * 1024) {
            throw std::invalid_argument("HTTP headers are too large");
        }
    }

    const auto header_end = raw_request.find("\r\n\r\n");
    const auto request = parse_http_request(raw_request);
    const auto content_length =
        content_length_from_headers(request);
    if (content_length > max_request_body_bytes) {
        throw PayloadTooLargeError("request body is too large");
    }
    const auto expected_size =
        header_end + 4 + content_length;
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
HttpResponse handle_import_project(const HttpRequest& request, const ServerOptions& options) {
    if (!options.import_root.has_value()) {
        return make_json_error(
            403,
            "Forbidden",
            "project import is disabled until --import-root is configured");
    }
    const auto source_path_text = trim(extract_json_string_field(request.body, "sourcePath", true));
    const auto requested_name = trim(extract_json_string_field(request.body, "name", false));
    if (source_path_text.empty()) {
        throw std::invalid_argument("sourcePath is required");
    }

    auto source_path = std::filesystem::path(source_path_text);
    if (!source_path.is_absolute()) {
        source_path = std::filesystem::absolute(source_path);
    }
    std::error_code error;
    if (std::filesystem::is_symlink(source_path, error) || error) {
        return make_json_error(
            400,
            "Bad Request",
            "sourcePath cannot be a symbolic link");
    }
    std::error_code import_error;
    const auto import_root = std::filesystem::weakly_canonical(
        *options.import_root,
        import_error);
    std::error_code source_error;
    const auto canonical_source = std::filesystem::weakly_canonical(
        source_path,
        source_error);
    if (import_error || source_error ||
        !std::filesystem::is_directory(import_root, import_error) ||
        import_error ||
        !std::filesystem::is_directory(canonical_source, source_error) ||
        source_error ||
        !path_is_within(canonical_source, import_root)) {
        return make_json_error(
            403,
            "Forbidden",
            "sourcePath is outside the configured import root");
    }
    const auto raw_name = requested_name.empty() ? source_path.filename().string() : requested_name;
    const auto project_id = sanitize_project_id(raw_name);

    const codefix::FileManager file_manager(std::filesystem::absolute(options.workspace_root));
    const auto layout = file_manager.import_source_tree(canonical_source, project_id);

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
HttpResponse handle_scan_project(const std::string& project_id, const ServerOptions& options) {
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
HttpResponse handle_diagnose_project(const std::string& project_id, const ServerOptions& options) {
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
HttpResponse handle_report_markdown(const std::string& project_id, const ServerOptions& options) {
    const auto normalized_id = sanitize_project_id(project_id);
    std::error_code error;
    const auto workspace = std::filesystem::weakly_canonical(
        options.workspace_root,
        error);
    const auto project_root = workspace / normalized_id;
    const auto report_dir = project_root / "reports";
    const auto requested = report_dir / "diagnosis.md";
    if (error || std::filesystem::is_symlink(project_root, error) || error ||
        std::filesystem::is_symlink(report_dir, error) || error ||
        std::filesystem::is_symlink(requested, error) || error) {
        return make_http_response(404, "Not Found", "text/plain; charset=utf-8", "diagnosis report not found\n");
    }
    const auto report_path = std::filesystem::weakly_canonical(requested, error);
    const auto report_size = std::filesystem::file_size(report_path, error);
    if (error || !path_is_within(report_path, workspace) ||
        !std::filesystem::is_regular_file(report_path, error) || error ||
        report_size > 4 * 1024 * 1024) {
        return make_http_response(404, "Not Found", "text/plain; charset=utf-8", "diagnosis report not found\n");
    }

    return make_http_response(200, "OK", "text/markdown; charset=utf-8", read_text_file(report_path));
}

// handle_test_flow_project 生成并运行已导入项目的自动测试工程。
// 测试闭环复用 TestGenerator/TestRunner，HTTP 层只负责任务目录定位和响应封装，避免复制 CLI 的测试执行逻辑。
HttpResponse handle_test_flow_project(const std::string& project_id, const ServerOptions& options) {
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

// render_model_runtime_metrics 只暴露固定低基数治理计数，不使用模型、部署或任务作为标签。
// 运维可以据此观察预算和熔断，同时不会把 prompt 或 provider 身份复制到监控系统。
std::string render_model_runtime_metrics(
    const codefix::diagnosis::ModelGatewayStatus& status) {
    std::ostringstream output;
    output << "# HELP codefix_model_requests_total Model runtime requests.\n"
           << "# TYPE codefix_model_requests_total counter\n"
           << "codefix_model_requests_total " << status.requests << '\n'
           << "# HELP codefix_model_active_requests Active admitted model requests.\n"
           << "# TYPE codefix_model_active_requests gauge\n"
           << "codefix_model_active_requests " << status.active_requests << '\n'
           << "# HELP codefix_model_admission_rejections_total Model requests rejected by concurrency admission.\n"
           << "# TYPE codefix_model_admission_rejections_total counter\n"
           << "codefix_model_admission_rejections_total "
           << status.admission_rejections << '\n'
           << "# HELP codefix_model_budget_rejections_total Model requests rejected by the fixed-window budget.\n"
           << "# TYPE codefix_model_budget_rejections_total counter\n"
           << "codefix_model_budget_rejections_total "
           << status.budget_rejections << '\n'
           << "# HELP codefix_model_budget_units_reserved_total Conservative budget units reserved before provider calls.\n"
           << "# TYPE codefix_model_budget_units_reserved_total counter\n"
           << "codefix_model_budget_units_reserved_total "
           << status.estimated_tokens_reserved << '\n'
           << "# HELP codefix_model_budget_units_remaining Estimated budget remaining in the current window.\n"
           << "# TYPE codefix_model_budget_units_remaining gauge\n"
           << "codefix_model_budget_units_remaining "
           << status.budget_tokens_remaining << '\n'
           << "# HELP codefix_model_redacted_values_total Sensitive values removed before provider calls.\n"
           << "# TYPE codefix_model_redacted_values_total counter\n"
           << "codefix_model_redacted_values_total "
           << status.redacted_values << '\n'
           << "# HELP codefix_model_filtered_instructions_total Prompt injection phrases neutralized before provider calls.\n"
           << "# TYPE codefix_model_filtered_instructions_total counter\n"
           << "codefix_model_filtered_instructions_total "
           << status.filtered_instructions << '\n'
           << "# HELP codefix_model_circuit_open Whether provider calls are currently blocked.\n"
           << "# TYPE codefix_model_circuit_open gauge\n"
           << "codefix_model_circuit_open "
           << (status.circuit_open ? 1 : 0) << '\n'
           << "# HELP codefix_model_circuit_openings_total Model circuit breaker openings.\n"
           << "# TYPE codefix_model_circuit_openings_total counter\n"
           << "codefix_model_circuit_openings_total "
           << status.circuit_openings << '\n';
    return output.str();
}

// render_model_shadow_metrics 只公开 Shadow 结果分类和聚合耗时，禁止 task 或模型文本成为标签。
std::string render_model_shadow_metrics(
    const codefix::api::DiagnosisModelShadowRuntimeStatus& status) {
    std::ostringstream output;
    output << "# HELP codefix_model_shadow_enabled Whether model RCA runs in shadow-only mode.\n"
           << "# TYPE codefix_model_shadow_enabled gauge\n"
           << "codefix_model_shadow_enabled " << (status.enabled ? 1 : 0) << '\n'
           << "# HELP codefix_model_shadow_observations_total Completed shadow observations.\n"
           << "# TYPE codefix_model_shadow_observations_total counter\n"
           << "codefix_model_shadow_observations_total " << status.observations << '\n'
           << "# HELP codefix_model_shadow_provider_successes_total Successful provider responses.\n"
           << "# TYPE codefix_model_shadow_provider_successes_total counter\n"
           << "codefix_model_shadow_provider_successes_total " << status.provider_successes << '\n'
           << "# HELP codefix_model_shadow_abstentions_total Valid model abstentions.\n"
           << "# TYPE codefix_model_shadow_abstentions_total counter\n"
           << "codefix_model_shadow_abstentions_total " << status.abstentions << '\n'
           << "# HELP codefix_model_shadow_invalid_evidence_total Model outputs with unknown evidence references.\n"
           << "# TYPE codefix_model_shadow_invalid_evidence_total counter\n"
           << "codefix_model_shadow_invalid_evidence_total " << status.invalid_evidence << '\n'
           << "# HELP codefix_model_shadow_invalid_contracts_total Other invalid model output contracts.\n"
           << "# TYPE codefix_model_shadow_invalid_contracts_total counter\n"
           << "codefix_model_shadow_invalid_contracts_total " << status.invalid_contracts << '\n'
           << "# HELP codefix_model_shadow_disagreements_total Evidence-signature disagreements with Rule RCA.\n"
           << "# TYPE codefix_model_shadow_disagreements_total counter\n"
           << "codefix_model_shadow_disagreements_total " << status.disagreements << '\n'
           << "# HELP codefix_model_shadow_persistence_failures_total Shadow artifact write failures.\n"
           << "# TYPE codefix_model_shadow_persistence_failures_total counter\n"
           << "codefix_model_shadow_persistence_failures_total " << status.persistence_failures << '\n'
           << "# HELP codefix_model_shadow_latency_milliseconds_total Aggregated shadow call latency.\n"
           << "# TYPE codefix_model_shadow_latency_milliseconds_total counter\n"
           << "codefix_model_shadow_latency_milliseconds_total " << status.latency_ms_total << '\n'
           << "# HELP codefix_model_shadow_latency_milliseconds_max Maximum observed shadow call latency.\n"
           << "# TYPE codefix_model_shadow_latency_milliseconds_max gauge\n"
           << "codefix_model_shadow_latency_milliseconds_max " << status.latency_ms_max << '\n'
           << "# HELP codefix_model_shadow_budget_units_total Estimated model budget units attributed to shadow calls.\n"
           << "# TYPE codefix_model_shadow_budget_units_total counter\n"
           << "codefix_model_shadow_budget_units_total " << status.estimated_budget_units << '\n';
    return output.str();
}

// Planner 指标只使用固定名称和聚合计数，不暴露 task、工具名、Prompt 或 Provider 正文。
std::string render_agent_planner_metrics(
    const codefix::diagnosis::AgentPlannerRuntimeStatus& status) {
    std::ostringstream output;
    output << "# HELP codefix_agent_planner_model_enabled Whether Planner model mode is enabled.\n"
           << "# TYPE codefix_agent_planner_model_enabled gauge\n"
           << "codefix_agent_planner_model_enabled "
           << (status.mode == codefix::diagnosis::AgentPlannerMode::RuleOnly ? 0 : 1) << '\n'
           << "# HELP codefix_agent_planner_decisions_total Coordinated Planner decisions.\n"
           << "# TYPE codefix_agent_planner_decisions_total counter\n"
           << "codefix_agent_planner_decisions_total " << status.decisions << '\n'
           << "# HELP codefix_agent_planner_model_attempts_total Planner provider attempts.\n"
           << "# TYPE codefix_agent_planner_model_attempts_total counter\n"
           << "codefix_agent_planner_model_attempts_total " << status.model_attempts << '\n'
           << "# HELP codefix_agent_planner_model_candidates_total Validated Planner model candidates.\n"
           << "# TYPE codefix_agent_planner_model_candidates_total counter\n"
           << "codefix_agent_planner_model_candidates_total " << status.model_candidates << '\n'
           << "# HELP codefix_agent_planner_model_rejections_total Rejected Planner model candidates or attempts.\n"
           << "# TYPE codefix_agent_planner_model_rejections_total counter\n"
           << "codefix_agent_planner_model_rejections_total " << status.model_rejections << '\n'
           << "# HELP codefix_agent_planner_model_effective_total Model-effective decisions.\n"
           << "# TYPE codefix_agent_planner_model_effective_total counter\n"
           << "codefix_agent_planner_model_effective_total " << status.model_effective << '\n'
           << "# HELP codefix_agent_planner_rule_effective_total Rule-effective decisions.\n"
           << "# TYPE codefix_agent_planner_rule_effective_total counter\n"
           << "codefix_agent_planner_rule_effective_total " << status.rule_effective << '\n'
           << "# HELP codefix_agent_planner_fallbacks_total Primary model fallbacks.\n"
           << "# TYPE codefix_agent_planner_fallbacks_total counter\n"
           << "codefix_agent_planner_fallbacks_total " << status.fallbacks << '\n'
           << "# HELP codefix_agent_planner_differences_total Shadow action differences.\n"
           << "# TYPE codefix_agent_planner_differences_total counter\n"
           << "codefix_agent_planner_differences_total " << status.different << '\n'
           << "# HELP codefix_agent_planner_equivalent_total Shadow-equivalent actions.\n"
           << "# TYPE codefix_agent_planner_equivalent_total counter\n"
           << "codefix_agent_planner_equivalent_total " << status.equivalent << '\n'
           << "# HELP codefix_agent_planner_budget_rejections_total Task budget gate rejections.\n"
           << "# TYPE codefix_agent_planner_budget_rejections_total counter\n"
           << "codefix_agent_planner_budget_rejections_total "
           << status.budget_gate_rejections << '\n'
           << "# HELP codefix_agent_planner_budget_units_total Estimated Planner budget units.\n"
           << "# TYPE codefix_agent_planner_budget_units_total counter\n"
           << "codefix_agent_planner_budget_units_total "
           << status.estimated_budget_units << '\n'
           << "# HELP codefix_agent_planner_latency_ms_total Total Planner provider latency in milliseconds.\n"
           << "# TYPE codefix_agent_planner_latency_ms_total counter\n"
           << "codefix_agent_planner_latency_ms_total "
           << status.latency_ms_total << '\n';
    output << "# HELP codefix_agent_planner_rejection_category_total Rejected Planner model results by fixed safe category.\n"
           << "# TYPE codefix_agent_planner_rejection_category_total counter\n";
    for (std::size_t index = 1;
         index < codefix::diagnosis::kModelPlannerRejectionCategoryCount;
         ++index) {
        const auto category = static_cast<
            codefix::diagnosis::ModelPlannerRejectionCategory>(index);
        output << "codefix_agent_planner_rejection_category_total{category=\""
               << codefix::diagnosis::to_string(category) << "\"} "
               << status.rejection_categories[index] << '\n';
    }
    return output.str();
}

// handle_request 是当前 C++ HTTP 服务的路由入口。
// CodeBuild 继续使用现有函数，通用诊断整组委托给 DiagnosisApiController。
HttpResponse handle_request(
    const HttpRequest& request,
    const ServerOptions& options,
    codefix::api::DiagnosisApiController& diagnosis_api,
    codefix::api::ApiGateway& gateway,
    RuntimeModelBundle& model_runtime) {
    if (request.method == "OPTIONS") {
        return make_empty_options_response();
    }

    const auto frontend =
        handle_frontend_asset(request, options);
    if (frontend.has_value()) {
        return *frontend;
    }

    if (request.method == "GET" && request.path == "/api/health") {
        return make_http_response(
            200,
            "OK",
            "application/json; charset=utf-8",
            make_health_body(
                options,
                diagnosis_api.mcp_runtime_status(),
                diagnosis_api.knowledge_runtime_status(),
                diagnosis_api.storage_runtime_status(),
                diagnosis_api.execution_slot_runtime_status(),
                diagnosis_api.event_notification_runtime_status(),
                diagnosis_api.streams_runtime_status(),
                gateway.status(),
                model_runtime.configured(),
                model_runtime.status(),
                diagnosis_api.model_shadow_runtime_status()));
    }

    if (request.method == "GET" && request.path == "/metrics") {
        return make_http_response(
            200,
            "OK",
            "text/plain; version=0.0.4; charset=utf-8",
            codefix::api::render_prometheus_metrics(
                diagnosis_api.mcp_runtime_status()) +
                codefix::api::render_task_event_notification_metrics(
                    diagnosis_api.event_notification_runtime_status()) +
                codefix::api::render_redis_streams_metrics(
                    diagnosis_api.streams_runtime_status()) +
                codefix::api::render_knowledge_runtime_metrics(
                    diagnosis_api.knowledge_runtime_status()) +
                codefix::api::render_execution_slot_metrics(
                    diagnosis_api.execution_slot_runtime_status()) +
                codefix::api::render_api_gateway_metrics(
                    gateway.status()) +
                render_model_runtime_metrics(model_runtime.status()) +
                render_model_shadow_metrics(
                    diagnosis_api.model_shadow_runtime_status()) +
                render_agent_planner_metrics(
                    diagnosis_api.agent_planner_status()));
    }

    if (request.path == "/api/model/status") {
        if (request.method != "GET") {
            return make_json_error(
                405, "Method Not Allowed", "method not allowed");
        }
        const auto status = model_runtime.status();
        const auto shadow = diagnosis_api.model_shadow_runtime_status();
        const auto planner = diagnosis_api.agent_planner_status();
        std::ostringstream body;
        body << "{\"configured\":"
             << (model_runtime.configured() ? "true" : "false")
             << ",\"credential_available\":"
             << (status.credential_available ? "true" : "false")
             << ",\"provider\":" << codefix::json::quote(status.provider)
             << ",\"model\":" << codefix::json::quote(status.model)
             << ",\"requests\":" << status.requests
             << ",\"succeeded\":" << status.succeeded
             << ",\"failed\":" << status.failed
             << ",\"structured_requests\":"
             << status.structured_requests
             << ",\"governance_enabled\":"
             << (status.governance_enabled ? "true" : "false")
             << ",\"deployment_id\":"
             << codefix::json::quote(status.deployment_id)
             << ",\"active_requests\":" << status.active_requests
             << ",\"admission_rejections\":"
             << status.admission_rejections
             << ",\"budget_rejections\":" << status.budget_rejections
             << ",\"redacted_values\":" << status.redacted_values
             << ",\"filtered_instructions\":"
             << status.filtered_instructions
             << ",\"estimated_tokens_reserved\":"
             << status.estimated_tokens_reserved
             << ",\"budget_requests_remaining\":"
             << status.budget_requests_remaining
             << ",\"budget_tokens_remaining\":"
             << status.budget_tokens_remaining
             << ",\"circuit_open\":"
             << (status.circuit_open ? "true" : "false")
             << ",\"circuit_open_rejections\":"
             << status.circuit_open_rejections
             << ",\"circuit_openings\":"
             << status.circuit_openings
             << ",\"shadow_rca\":{\"enabled\":"
             << (shadow.enabled ? "true" : "false")
             << ",\"observations\":" << shadow.observations
             << ",\"provider_successes\":" << shadow.provider_successes
             << ",\"abstentions\":" << shadow.abstentions
             << ",\"invalid_evidence\":" << shadow.invalid_evidence
             << ",\"invalid_contracts\":" << shadow.invalid_contracts
             << ",\"disagreements\":" << shadow.disagreements
             << ",\"persistence_failures\":" << shadow.persistence_failures
             << ",\"latency_ms_total\":" << shadow.latency_ms_total
             << ",\"latency_ms_max\":" << shadow.latency_ms_max
             << ",\"estimated_budget_units\":"
             << shadow.estimated_budget_units
             << "},\"agent_planner\":{\"mode\":"
             << codefix::json::quote(
                    std::string(codefix::diagnosis::to_string(planner.mode)))
             << ",\"model_configured\":"
             << (planner.model_configured ? "true" : "false")
             << ",\"primary_approved\":"
             << (planner.primary_approved ? "true" : "false")
             << ",\"decisions\":" << planner.decisions
             << ",\"model_attempts\":" << planner.model_attempts
             << ",\"model_candidates\":" << planner.model_candidates
             << ",\"model_rejections\":" << planner.model_rejections
             << ",\"model_effective\":" << planner.model_effective
             << ",\"rule_effective\":" << planner.rule_effective
             << ",\"fallbacks\":" << planner.fallbacks
             << ",\"equivalent\":" << planner.equivalent
             << ",\"different\":" << planner.different
             << ",\"budget_gate_rejections\":"
             << planner.budget_gate_rejections
             << ",\"latency_ms_total\":" << planner.latency_ms_total
             << ",\"estimated_budget_units\":"
             << planner.estimated_budget_units
             << ",\"rejection_categories\":{";
        for (std::size_t index = 1;
             index < codefix::diagnosis::kModelPlannerRejectionCategoryCount;
             ++index) {
            if (index > 1) body << ',';
            const auto category = static_cast<
                codefix::diagnosis::ModelPlannerRejectionCategory>(index);
            body << codefix::json::quote(
                        std::string(codefix::diagnosis::to_string(category)))
                 << ':' << planner.rejection_categories[index];
        }
        body << "}}}\n";
        return make_http_response(
            200, "OK", "application/json; charset=utf-8", body.str());
    }

    if (request.path == "/api/model/analyze") {
        if (!options.enable_model_canary_api) {
            return make_json_error(
                404,
                "Not Found",
                "model canary API is disabled");
        }
        if (request.method != "POST") {
            return make_json_error(
                405, "Method Not Allowed", "method not allowed");
        }
        auto* model = model_runtime.gateway();
        if (model == nullptr) {
            return make_json_error(
                503, "Service Unavailable", "model runtime is not configured");
        }
        codefix::json::Value root;
        try {
            root = codefix::json::parse(request.body);
        } catch (const std::exception&) {
            return make_json_error(
                400, "Bad Request", "request body is not valid JSON");
        }
        if (root.type != codefix::json::Type::Object ||
            root.object.size() != 1) {
            return make_json_error(
                400, "Bad Request", "request must contain only prompt");
        }
        const codefix::json::Value* prompt =
            codefix::json::find(root, "prompt");
        if (prompt == nullptr ||
            prompt->type != codefix::json::Type::String ||
            prompt->text.empty()) {
            return make_json_error(
                400, "Bad Request", "prompt must be a non-empty string");
        }
        const auto generated = model->generate(
            "interactive-model-analysis",
            prompt->text);
        if (!generated.success) {
            const bool invalid_request =
                generated.error_message == "invalid model analysis request";
            const bool missing_credential =
                generated.error_message ==
                "model API credential is unavailable";
            const bool governed_unavailable =
                generated.error_message ==
                    "model runtime is disabled by governance" ||
                generated.error_message ==
                    "model runtime admission rejected" ||
                generated.error_message ==
                    "model runtime budget exhausted" ||
                generated.error_message ==
                    "model runtime circuit is open";
            return make_json_error(
                invalid_request
                    ? 400
                    : ((missing_credential || governed_unavailable)
                           ? 503
                           : 502),
                invalid_request
                    ? "Bad Request"
                    : ((missing_credential || governed_unavailable)
                           ? "Service Unavailable"
                           : "Bad Gateway"),
                generated.error_message);
        }
        const auto status = model->status();
        std::ostringstream body;
        body << "{\"status\":\"ok\",\"classification\":"
             << "\"advisory_non_evidence\",\"provider\":"
             << codefix::json::quote(status.provider)
             << ",\"model\":" << codefix::json::quote(status.model)
             << ",\"analysis\":"
             << codefix::json::quote(generated.output) << "}\n";
        return make_http_response(
            200, "OK", "application/json; charset=utf-8", body.str());
    }

    if (codefix::api::DiagnosisApiController::handles(
            request.path)) {
        return make_diagnosis_api_response(
            diagnosis_api.handle(
                request.method,
                request.path,
                request.body));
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
        const auto written = ::send(
            client_fd,
            response.data() + sent,
            response.size() - sent,
            MSG_NOSIGNAL);
        if (written <= 0) {
            throw std::runtime_error(std::string("send failed: ") + std::strerror(errno));
        }
        sent += static_cast<std::size_t>(written);
    }
}

std::string make_sse_headers() {
    std::ostringstream response;
    response << "HTTP/1.1 200 OK\r\n";
    response << "Content-Type: text/event-stream; charset=utf-8\r\n";
    response << "Cache-Control: no-cache\r\n";
    response << "Access-Control-Allow-Origin: *\r\n";
    response << "Access-Control-Allow-Headers: Authorization, Content-Type, Last-Event-ID\r\n";
    response << "X-Accel-Buffering: no\r\n";
    response << "Connection: close\r\n\r\n";
    return response.str();
}

void configure_client_timeouts(int client_fd) {
    timeval timeout{};
    timeout.tv_sec = 5;
    if (::setsockopt(
            client_fd,
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)) < 0 ||
        ::setsockopt(
            client_fd,
            SOL_SOCKET,
            SO_SNDTIMEO,
            &timeout,
            sizeof(timeout)) < 0) {
        throw std::runtime_error(
            std::string("cannot configure client timeout: ") +
            std::strerror(errno));
    }
}

std::string event_stream_task_id(
    const std::string& path) {
    const auto parts = split_path(path);
    return parts.size() == 6
               ? parts[3]
               : std::string{};
}

// handle_event_stream 发送持久化历史后等待新事件；Last-Event-ID 只控制重放游标。
// 终态、客户端断开或服务停止都会关闭连接，慢客户端由 socket 超时释放。
void handle_event_stream(
    int client_fd,
    const HttpRequest& request,
    codefix::api::CodeFixHttpApplication& application) {
    const auto rejection = application.authorize_event_stream(request);
    if (rejection.has_value()) {
        send_all(
            client_fd,
            serialize_http_response(*rejection));
        return;
    }
    if (request.method != "GET") {
        send_all(
            client_fd,
            serialize_http_response(
                make_json_error(
                    405,
                    "Method Not Allowed",
                    "method not allowed")));
        return;
    }
    const auto last_event =
        request.headers.find("last-event-id");
    std::string cursor =
        last_event == request.headers.end()
            ? std::string{}
            : last_event->second;
    auto batch = application.wait_for_events(
        event_stream_task_id(request.path),
        cursor,
        0);
    if (batch.status_code != 200) {
        send_all(
            client_fd,
            serialize_http_response(
                make_http_response(
                    batch.status_code,
                    reason_phrase(batch.status_code),
                    "application/json; charset=utf-8",
                    batch.body)));
        return;
    }

    send_all(client_fd, make_sse_headers());
    while (server_running != 0) {
        send_all(client_fd, batch.body);
        cursor = batch.last_event_id;
        if (batch.terminal) {
            return;
        }
        batch = application.wait_for_events(
            event_stream_task_id(request.path),
            cursor,
            application.options().sse_wait_ms);
        if (batch.status_code != 200) {
            return;
        }
    }
}

// handle_client 隔离单个连接的读取和发送失败，使 SSE 断线不会影响监听循环。
void handle_client(
    int client_fd,
    std::string peer_address,
    const ServerOptions& options,
    codefix::api::CodeFixHttpApplication& application) {
    bool response_started = false;
    try {
        configure_client_timeouts(client_fd);
        const auto raw_request = read_http_request(
            client_fd,
            options.max_request_body_bytes);
        if (!raw_request.empty()) {
            auto request = parse_http_request(raw_request);
            request.peer_address = std::move(peer_address);
            if (codefix::api::CodeFixHttpApplication::
                    handles_event_stream(request.path)) {
                response_started = true;
                handle_event_stream(
                    client_fd,
                    request,
                    application);
            } else {
                const auto response = application.handle(request);
                send_all(
                    client_fd,
                    serialize_http_response(response));
            }
        }
    } catch (const PayloadTooLargeError& error) {
        if (!response_started) {
            try {
                send_all(
                    client_fd,
                    serialize_http_response(
                        make_json_error(
                            413,
                            "Payload Too Large",
                            error.what())));
            } catch (const std::exception&) {
            }
        }
    } catch (const std::exception& error) {
        if (!response_started) {
            try {
                send_all(
                    client_fd,
                    serialize_http_response(
                        make_json_error(
                            400,
                            "Bad Request",
                            error.what())));
            } catch (const std::exception&) {
            }
        }
    }
    ::shutdown(client_fd, SHUT_RDWR);
    ::close(client_fd);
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

// run_server 使用有上限的并发连接任务承载普通请求和 SSE，SIGTERM 后等待连接与 Worker 收尾。
// 连接并发属于协议适配层；诊断任务仍由 DiagnosisWorker 的单写者队列串行执行。
void run_server(const ServerOptions& options) {
    codefix::api::CodeFixHttpApplication application(options);
    const int server_fd = create_listen_socket(options);
    std::cout << "CodeFix C++ server listening on http://" << options.host << ':' << options.port << "/api\n";
    std::cout << "workspace_root=" << std::filesystem::absolute(options.workspace_root).lexically_normal().string()
              << '\n';
    std::cout << "diagnosis_workspace_root="
              << std::filesystem::absolute(
                     options.diagnosis_workspace_root)
                     .lexically_normal()
                     .string()
              << '\n';
    std::cout << "frontend_root="
              << std::filesystem::absolute(
                     options.frontend_root)
                     .lexically_normal()
                     .string()
              << '\n';

    std::signal(SIGINT, request_server_stop);
    std::signal(SIGTERM, request_server_stop);
    server_running = 1;
    std::vector<std::future<void>> clients;

    while (server_running != 0) {
        clients.erase(
            std::remove_if(
                clients.begin(),
                clients.end(),
                [](std::future<void>& client) {
                    return client.wait_for(
                               std::chrono::milliseconds(0)) ==
                           std::future_status::ready;
                }),
            clients.end());

        pollfd listener{};
        listener.fd = server_fd;
        listener.events = POLLIN;
        const int ready = ::poll(&listener, 1, 200);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            throw std::runtime_error(
                std::string("poll failed: ") +
                std::strerror(errno));
        }
        if (ready == 0 ||
            (listener.revents & POLLIN) == 0) {
            continue;
        }

        sockaddr_in client_address{};
        socklen_t client_length = sizeof(client_address);
        const int client_fd = ::accept(server_fd, reinterpret_cast<sockaddr*>(&client_address), &client_length);
        if (client_fd < 0) {
            std::cerr << "accept failed: " << std::strerror(errno) << '\n';
            continue;
        }
        char peer_buffer[INET_ADDRSTRLEN]{};
        const char* peer_value = ::inet_ntop(
            AF_INET,
            &client_address.sin_addr,
            peer_buffer,
            sizeof(peer_buffer));
        const std::string peer_address = peer_value == nullptr
            ? "unknown"
            : std::string(peer_value);

        if (clients.size() >= kMaxConcurrentClients) {
            try {
                send_all(
                    client_fd,
                    serialize_http_response(
                        make_json_error(
                            503,
                            "Service Unavailable",
                            "too many concurrent clients")));
            } catch (const std::exception&) {
            }
            ::close(client_fd);
            continue;
        }
        clients.push_back(std::async(
            std::launch::async,
            [client_fd, peer_address, &options, &application]() {
                handle_client(
                    client_fd,
                    peer_address,
                    options,
                    application);
            }));
    }

    ::close(server_fd);
    for (auto& client : clients) {
        client.wait();
    }
}

constexpr std::string_view kInternalAgentPrefix =
    "/internal/v1/agent";
constexpr std::string_view kPublicAgentPrefix = "/api/agent";

bool is_internal_agent_path(std::string_view path) {
    return path == kInternalAgentPrefix ||
           (path.size() > kInternalAgentPrefix.size() &&
            path.substr(0, kInternalAgentPrefix.size()) ==
                kInternalAgentPrefix &&
            path[kInternalAgentPrefix.size()] == '/');
}

std::string public_agent_path(std::string_view path) {
    if (!is_internal_agent_path(path)) {
        return std::string(path);
    }
    return std::string(kPublicAgentPrefix) +
           std::string(path.substr(kInternalAgentPrefix.size()));
}

bool constant_time_equal(
    std::string_view left,
    std::string_view right) {
    const std::size_t length = std::max(left.size(), right.size());
    std::size_t difference = left.size() ^ right.size();
    for (std::size_t index = 0; index < length; ++index) {
        const unsigned char left_value = index < left.size()
            ? static_cast<unsigned char>(left[index])
            : 0;
        const unsigned char right_value = index < right.size()
            ? static_cast<unsigned char>(right[index])
            : 0;
        difference |= left_value ^ right_value;
    }
    return difference == 0;
}

// InternalServiceBoundary 只认证 FastAPI 到 C++ 的服务身份并重写固定 Agent 前缀；
// 调用者 Bearer 仍交给既有 ApiGateway，因此服务 token 不能绕过用户 scope。
class InternalServiceBoundary {
public:
    explicit InternalServiceBoundary(const ServerOptions& options) {
        if (!options.internal_service_token_environment.has_value()) {
            return;
        }
        const char* value = std::getenv(
            options.internal_service_token_environment->c_str());
        if (value == nullptr) {
            throw std::invalid_argument(
                "internal service token environment is unavailable");
        }
        token_ = value;
        if (token_.size() < 32 || token_.size() > 4096 ||
            token_.find('\r') != std::string::npos ||
            token_.find('\n') != std::string::npos) {
            token_.clear();
            throw std::invalid_argument(
                "internal service token is invalid");
        }
    }

    std::optional<HttpResponse> normalize(
        const HttpRequest& request,
        HttpRequest* normalized) const {
        *normalized = request;
        if (!is_internal_agent_path(request.path)) {
            return std::nullopt;
        }
        const auto provided = request.headers.find(
            "x-codefix-internal-token");
        if (token_.empty() || provided == request.headers.end() ||
            !constant_time_equal(provided->second, token_)) {
            return make_http_response(
                401,
                "Unauthorized",
                "application/json; charset=utf-8",
                "{\"error\":\"internal service authentication denied\","
                "\"category\":\"internal_service_authentication_denied\"}\n");
        }
        normalized->path = public_agent_path(request.path);
        return std::nullopt;
    }

private:
    std::string token_;
};

} // namespace

// main 是正式 C++ HTTP 服务的入口。
// 它只负责启动 HTTP 层，后续业务接口应继续复用 codefix_core 中的服务和模型，避免复制 CLI 逻辑。
namespace codefix {
namespace api {

class CodeFixHttpApplication::Impl {
public:
    explicit Impl(HttpServerOptions value)
        : options(std::move(value)),
          internal_service(options),
          gateway(options.gateway_config_path),
          model_runtime(
              options.model_config_path,
              options.enable_model_assisted_rca ||
                  options.enable_model_shadow_rca ||
                  options.enable_model_canary_api,
              options.enable_model_report_localization,
              options.agent_planner_policy.mode !=
                  diagnosis::AgentPlannerMode::RuleOnly),
          diagnosis_api(
              options.knowledge_root,
              options.diagnosis_workspace_root,
              DiagnosisRepositoryBackend::Sqlite,
              options.mcp_config_path,
              options.knowledge_config_path,
              options.diagnosis_runtime_config_path,
              model_runtime.gateway(),
              options.enable_model_assisted_rca,
              options.enable_model_shadow_rca,
              model_runtime.report_localization_gateway(),
              options.enable_model_report_localization,
              options.enable_fixture_tools,
              model_runtime.agent_planner_gateway(),
              options.agent_planner_policy) {}

    HttpServerOptions options;
    InternalServiceBoundary internal_service;
    ApiGateway gateway;
    RuntimeModelBundle model_runtime;
    DiagnosisApiController diagnosis_api;
};

HttpApplicationResponse make_gateway_rejection(
    const ApiGatewayDecision& decision) {
    HttpApplicationResponse response = make_http_response(
        decision.status_code,
        reason_phrase(decision.status_code),
        "application/json; charset=utf-8",
        "{\"error\":\"gateway request denied\",\"category\":\"" +
            json_escape(decision.category) + "\"}\n");
    if (decision.status_code == 401) {
        response.headers["WWW-Authenticate"] = "Bearer";
    }
    if (decision.status_code == 429 &&
        decision.retry_after_seconds > 0) {
        response.headers["Retry-After"] =
            std::to_string(decision.retry_after_seconds);
    }
    return response;
}

HttpServerOptions parse_http_server_options(
    int argc,
    char** argv) {
    return parse_options(argc, argv);
}

CodeFixHttpApplication::CodeFixHttpApplication(
    HttpServerOptions options)
    : impl_(std::make_unique<Impl>(std::move(options))) {}

CodeFixHttpApplication::~CodeFixHttpApplication() = default;

// handle 在传输框架之外执行统一路由，并在进入业务层前再次守住请求体上限。
HttpApplicationResponse CodeFixHttpApplication::handle(
    const HttpApplicationRequest& request) {
    if (request.body.size() >
        impl_->options.max_request_body_bytes) {
        return make_json_error(
            413,
            "Payload Too Large",
            "request body is too large");
    }
    HttpApplicationRequest normalized;
    const auto internal_rejection =
        impl_->internal_service.normalize(request, &normalized);
    if (internal_rejection.has_value()) {
        return *internal_rejection;
    }
    const ApiGatewayDecision decision = impl_->gateway.evaluate(
        ApiGatewayRequest{
            normalized.method,
            normalized.path,
            normalized.headers,
            normalized.peer_address});
    if (!decision.allowed) {
        return make_gateway_rejection(decision);
    }
    return handle_request(
        normalized,
        impl_->options,
        impl_->diagnosis_api,
        impl_->gateway,
        impl_->model_runtime);
}

// authorize_event_stream 复用普通 API 的网关决策，避免 SSE 传输绕过身份与限流边界。
std::optional<HttpApplicationResponse>
CodeFixHttpApplication::authorize_event_stream(
    const HttpApplicationRequest& request) {
    HttpApplicationRequest normalized;
    const auto internal_rejection =
        impl_->internal_service.normalize(request, &normalized);
    if (internal_rejection.has_value()) {
        return internal_rejection;
    }
    const ApiGatewayDecision decision = impl_->gateway.evaluate(
        ApiGatewayRequest{
            normalized.method,
            normalized.path,
            normalized.headers,
            normalized.peer_address});
    return decision.allowed
        ? std::nullopt
        : std::optional<HttpApplicationResponse>(
              make_gateway_rejection(decision));
}

// wait_for_events 只暴露持久化事件批次，传输层可自行选择长连接或短轮询式 SSE。
DiagnosisEventStreamBatch CodeFixHttpApplication::wait_for_events(
    std::string_view task_id,
    std::string_view last_event_id,
    std::uint64_t timeout_ms) {
    return impl_->diagnosis_api.wait_for_events(
        task_id,
        last_event_id,
        timeout_ms);
}

bool CodeFixHttpApplication::handles_event_stream(
    std::string_view path) noexcept {
    return DiagnosisApiController::handles_event_stream(
        public_agent_path(path));
}

std::string CodeFixHttpApplication::event_stream_task_id(
    std::string_view path) {
    return ::event_stream_task_id(public_agent_path(path));
}

const HttpServerOptions& CodeFixHttpApplication::options()
    const noexcept {
    return impl_->options;
}

ApiGatewayRuntimeStatus
CodeFixHttpApplication::gateway_runtime_status() const {
    return impl_->gateway.status();
}

void run_legacy_http_server(const HttpServerOptions& options) {
    run_server(options);
}

} // namespace api
} // namespace codefix
