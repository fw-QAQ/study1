cmake_minimum_required(VERSION 3.16)

project(CodeFixAgent LANGUAGES CXX)

find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)

# 顶层 CMake 先构建可复用核心、CLI 和最小 HTTP 服务骨架。
# 当前阶段仍保持 CLI 可用，同时逐步把正式 Web API 接到同一个 codefix_core 上。
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# codefix_core 保存可被 CLI、Web API 和后台任务复用的业务模块。
add_library(codefix_core STATIC
    backend/src/AgentService.cpp
    backend/src/BuildRunner.cpp
    backend/src/CodeContextReader.cpp
    backend/src/DiagnosisService.cpp
    backend/src/FileManager.cpp
    backend/src/Json.cpp
    backend/src/LogParser.cpp
    backend/src/ProjectScanner.cpp
    backend/src/ReportGenerator.cpp
    backend/src/TestGenerator.cpp
    backend/src/TestRunner.cpp
    backend/src/diagnosis/Deserialization.cpp
    backend/src/diagnosis/DiagnosisDomainHandler.cpp
    backend/src/diagnosis/DiagnosisOrchestrator.cpp
    backend/src/diagnosis/DiagnosisReportGenerator.cpp
    backend/src/diagnosis/DiagnosisTaskManager.cpp
    backend/src/diagnosis/DiagnosisWorker.cpp
    backend/src/diagnosis/EmbeddingProvider.cpp
    backend/src/diagnosis/EvidenceStore.cpp
    backend/src/diagnosis/FileDiagnosisRepository.cpp
    backend/src/diagnosis/Models.cpp
    backend/src/diagnosis/KnowledgeService.cpp
    backend/src/diagnosis/KnowledgeRetriever.cpp
    backend/src/diagnosis/HybridKnowledgeRetriever.cpp
    backend/src/diagnosis/McpToolCatalog.cpp
    backend/src/diagnosis/PythonSdkMcpGateway.cpp
    backend/src/diagnosis/RootCauseAnalyzer.cpp
    backend/src/diagnosis/Api5xxDiagnosisService.cpp
    backend/src/diagnosis/Api5xxDomainHandler.cpp
    backend/src/diagnosis/DbSlowQueryDiagnosisService.cpp
    backend/src/diagnosis/DbSlowQueryDomainHandler.cpp
    backend/src/diagnosis/RedisOomDiagnosisService.cpp
    backend/src/diagnosis/RedisOomDomainHandler.cpp
    backend/src/diagnosis/Serialization.cpp
    backend/src/diagnosis/SkillRegistry.cpp
    backend/src/diagnosis/SkillRouter.cpp
    backend/src/diagnosis/SqliteDiagnosisRepository.cpp
    backend/src/diagnosis/TaskEventFactory.cpp
    backend/src/diagnosis/TaskEventOutbox.cpp
    backend/src/diagnosis/ToolExecutor.cpp
    backend/src/diagnosis/ToolRegistry.cpp
    backend/src/diagnosis/VectorKnowledgeIndex.cpp
    backend/src/diagnosis/VectorKnowledgeRetriever.cpp
)

target_include_directories(codefix_core PUBLIC backend/include)
target_link_libraries(codefix_core PUBLIC Threads::Threads SQLite::SQLite3)

# codefix_http_api 是协议适配层，只依赖 codefix_core，不把 HTTP/JSON 类型反向放入核心库。
add_library(codefix_http_api STATIC
    backend/src/api/DiagnosisApiController.cpp)
target_include_directories(codefix_http_api PUBLIC backend/include)
target_link_libraries(codefix_http_api PUBLIC codefix_core)

# codefix_mvp 只负责命令行协议，核心业务由 codefix_core 提供。
add_executable(codefix_mvp backend/src/main.cpp)
target_link_libraries(codefix_mvp PRIVATE codefix_core)

if(UNIX)
    # codefix_http_server_support 提供共享应用路由，并暂时包含旧 socket 传输以支持阶段 33 对照回退。
    add_library(codefix_http_server_support STATIC
        backend/src/server_main.cpp)
    target_include_directories(codefix_http_server_support
        PUBLIC backend/include)
    target_link_libraries(codefix_http_server_support
        PUBLIC codefix_core codefix_http_api)

    # codefix_server 保留手写 socket 传输；codefix_drogon_server 是新的正式候选适配器。
    add_executable(codefix_server
        backend/src/legacy_server_main.cpp)
    target_link_libraries(codefix_server
        PRIVATE codefix_http_server_support)

    find_package(Drogon CONFIG REQUIRED)
    add_executable(codefix_drogon_server
        backend/src/drogon_server_main.cpp)
    target_link_libraries(codefix_drogon_server
        PRIVATE codefix_http_server_support Drogon::Drogon)
endif()

include(CTest)
if(BUILD_TESTING)
    # 阶段 20 使用独立冒烟程序验证通用模型，避免把测试入口耦合进现有 CLI 命令路由。
    add_executable(codefix_diagnosis_models_smoke
        backend/tests/DiagnosisModelsSmoke.cpp)
    target_link_libraries(codefix_diagnosis_models_smoke PRIVATE codefix_core)

    add_test(NAME diagnosis_models_smoke COMMAND codefix_diagnosis_models_smoke)
    set_tests_properties(diagnosis_models_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "generic_models=ok")

    # 阶段 21 独立验证 Skill 元数据、规则路由和工具白名单，不接入工具执行。
    add_executable(codefix_skill_routing_smoke
        backend/tests/SkillRoutingSmoke.cpp)
    target_link_libraries(codefix_skill_routing_smoke PRIVATE codefix_core)

    add_test(NAME skill_routing_smoke COMMAND codefix_skill_routing_smoke)
    set_tests_properties(skill_routing_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "skill_routing=ok")

    # 阶段 22 验证 Markdown 分块、中英分词、BM25 排序和 Skill 知识范围隔离。
    add_executable(codefix_knowledge_service_smoke
        backend/tests/KnowledgeServiceSmoke.cpp)
    target_link_libraries(codefix_knowledge_service_smoke PRIVATE codefix_core)

    add_test(NAME knowledge_service_smoke
        COMMAND codefix_knowledge_service_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge")
    set_tests_properties(knowledge_service_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "knowledge_retrieval=ok")

    # 阶段 34 验证统一语料向量化、Skill scope、加权 RRF 去重和向量故障时的 BM25 回退。
    add_executable(codefix_hybrid_knowledge_smoke
        backend/tests/HybridKnowledgeRetrieverSmoke.cpp)
    target_link_libraries(codefix_hybrid_knowledge_smoke
        PRIVATE codefix_core)

    add_test(NAME hybrid_knowledge_smoke
        COMMAND codefix_hybrid_knowledge_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge")
    set_tests_properties(hybrid_knowledge_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "hybrid_knowledge_retrieval=ok")

    # 阶段 35 验证 MCP 发现只能发布本地批准的只读合同，并继续经过 ToolExecutor 审计。
    add_executable(codefix_mcp_tool_catalog_smoke
        backend/tests/McpToolCatalogSmoke.cpp)
    target_link_libraries(codefix_mcp_tool_catalog_smoke
        PRIVATE codefix_core)

    add_test(NAME mcp_tool_catalog_smoke
        COMMAND codefix_mcp_tool_catalog_smoke
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/mcp-tool-catalog")
    set_tests_properties(mcp_tool_catalog_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "mcp_tool_catalog=ok")

    # 阶段 23 验证工具合同、风险策略、CodeBuild 适配器和 ToolCall 审计持久化。
    add_executable(codefix_tool_executor_smoke
        backend/tests/ToolExecutorSmoke.cpp)
    target_link_libraries(codefix_tool_executor_smoke PRIVATE codefix_core)

    add_test(NAME tool_executor_smoke
        COMMAND codefix_tool_executor_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/tool-executor")
    set_tests_properties(tool_executor_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "tool_policy=ok")

    # 阶段 24 验证 ToolCall 证据标准化、支持/冲突分析和带 evidence_id 的报告。
    add_executable(codefix_evidence_report_smoke
        backend/tests/EvidenceReportSmoke.cpp)
    target_link_libraries(codefix_evidence_report_smoke PRIVATE codefix_core)

    add_test(NAME evidence_report_smoke
        COMMAND codefix_evidence_report_smoke
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/evidence-report")
    set_tests_properties(evidence_report_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "evidence_report=ok")

    # 阶段 25 验证首个 Redis OOM Skill 的路由、只读取证、领域规则和完整报告。
    add_executable(codefix_redis_oom_diagnosis_smoke
        backend/tests/RedisOomDiagnosisSmoke.cpp)
    target_link_libraries(codefix_redis_oom_diagnosis_smoke PRIVATE codefix_core)

    add_test(NAME redis_oom_diagnosis_smoke
        COMMAND codefix_redis_oom_diagnosis_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/redis-oom")
    set_tests_properties(redis_oom_diagnosis_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "redis_report=ok")

    # 阶段 30 验证 API 5xx Skill 的五步只读取证、领域判断和证据化报告。
    add_executable(codefix_api_5xx_diagnosis_smoke
        backend/tests/Api5xxDiagnosisSmoke.cpp)
    target_link_libraries(codefix_api_5xx_diagnosis_smoke PRIVATE codefix_core)

    add_test(NAME api_5xx_diagnosis_smoke
        COMMAND codefix_api_5xx_diagnosis_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/api-5xx")
    set_tests_properties(api_5xx_diagnosis_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "api_5xx_report=ok")

    # 阶段 31 验证数据库慢查询 Skill 的四步只读取证、SQL 边界和证据化报告。
    add_executable(codefix_db_slow_query_diagnosis_smoke
        backend/tests/DbSlowQueryDiagnosisSmoke.cpp)
    target_link_libraries(codefix_db_slow_query_diagnosis_smoke PRIVATE codefix_core)

    add_test(NAME db_slow_query_diagnosis_smoke
        COMMAND codefix_db_slow_query_diagnosis_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/db-slow-query")
    set_tests_properties(db_slow_query_diagnosis_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "db_slow_query_report=ok")

    # 阶段 26 验证通用编排器、领域注册、Repository、TaskEvent 和外部扩展端口。
    add_executable(codefix_diagnosis_orchestrator_smoke
        backend/tests/DiagnosisOrchestratorSmoke.cpp)
    target_link_libraries(codefix_diagnosis_orchestrator_smoke PRIVATE codefix_core)

    add_test(NAME diagnosis_orchestrator_smoke
        COMMAND codefix_diagnosis_orchestrator_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/orchestrator")
    set_tests_properties(diagnosis_orchestrator_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "orchestrator=ok")

    # 阶段 27 先直接验证 HTTP 适配层，再在 Unix 上启动真实 socket 服务做端到端请求。
    add_executable(codefix_diagnosis_api_controller_smoke
        backend/tests/DiagnosisApiControllerSmoke.cpp)
    target_link_libraries(codefix_diagnosis_api_controller_smoke
        PRIVATE codefix_http_api)

    add_test(NAME diagnosis_api_controller_smoke
        COMMAND codefix_diagnosis_api_controller_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/diagnosis-api-controller")
    set_tests_properties(diagnosis_api_controller_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "diagnosis_api_controller=ok")

    # 阶段 28 验证文件查询模型可恢复，并拒绝不兼容版本和越界报告引用。
    add_executable(codefix_diagnosis_repository_recovery_smoke
        backend/tests/DiagnosisRepositoryRecoverySmoke.cpp)
    target_link_libraries(codefix_diagnosis_repository_recovery_smoke
        PRIVATE codefix_http_api)

    add_test(NAME diagnosis_repository_recovery_smoke
        COMMAND codefix_diagnosis_repository_recovery_smoke
            "${CMAKE_CURRENT_SOURCE_DIR}/knowledge"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/diagnosis-recovery")
    set_tests_properties(diagnosis_repository_recovery_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "repository_path_guard=ok")

    # 阶段 29 验证有界队列的 FIFO、背压和排空关闭，不依赖真实领域执行速度。
    add_executable(codefix_diagnosis_worker_smoke
        backend/tests/DiagnosisWorkerSmoke.cpp)
    target_link_libraries(codefix_diagnosis_worker_smoke
        PRIVATE codefix_core)

    add_test(NAME diagnosis_worker_smoke
        COMMAND codefix_diagnosis_worker_smoke
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/diagnosis-worker")
    set_tests_properties(diagnosis_worker_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "diagnosis_worker_shutdown=ok")

    # 阶段 32 验证 SQLite 事务、租约互斥、重试/dead-letter 和 outbox 重放。
    add_executable(codefix_sqlite_diagnosis_runtime_smoke
        backend/tests/SqliteDiagnosisRuntimeSmoke.cpp)
    target_link_libraries(codefix_sqlite_diagnosis_runtime_smoke
        PRIVATE codefix_core)

    add_test(NAME sqlite_diagnosis_runtime_smoke
        COMMAND codefix_sqlite_diagnosis_runtime_smoke
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/sqlite-runtime")
    set_tests_properties(sqlite_diagnosis_runtime_smoke PROPERTIES
        PASS_REGULAR_EXPRESSION "sqlite_dead_letter=ok")

    if(UNIX)
        find_package(Python3 REQUIRED COMPONENTS Interpreter)

        # 阶段 36 用真实官方 Python SDK 服务验证 stdio 发现、调用、超时、环境白名单和目录变化。
        add_executable(codefix_python_sdk_mcp_gateway_smoke
            backend/tests/PythonSdkMcpGatewaySmoke.cpp)
        target_link_libraries(codefix_python_sdk_mcp_gateway_smoke
            PRIVATE codefix_core)
        execute_process(
            COMMAND "${Python3_EXECUTABLE}" -c "import mcp"
            RESULT_VARIABLE CODEFIX_MCP_SDK_IMPORT_STATUS
            OUTPUT_QUIET
            ERROR_QUIET)
        if(CODEFIX_MCP_SDK_IMPORT_STATUS EQUAL 0)
            add_test(NAME python_sdk_mcp_gateway_smoke
                COMMAND codefix_python_sdk_mcp_gateway_smoke
                    "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/mcp_stdio_bridge.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}/backend/tests/fixtures/mcp_test_server.py"
                    "${CMAKE_CURRENT_SOURCE_DIR}"
                    "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/python-sdk-mcp")
            set_tests_properties(python_sdk_mcp_gateway_smoke PROPERTIES
                PASS_REGULAR_EXPRESSION "python_sdk_mcp_gateway=ok"
                TIMEOUT 45)

            add_test(NAME mcp_runtime_diagnosis_http_api_smoke
                COMMAND "${Python3_EXECUTABLE}"
                    "${CMAKE_CURRENT_SOURCE_DIR}/scripts/smoke_diagnosis_api.py"
                    --server-bin "$<TARGET_FILE:codefix_drogon_server>"
                    --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
                    --mcp-config
                    "${CMAKE_CURRENT_SOURCE_DIR}/config/mcp-stdio.example.json")
            set_tests_properties(mcp_runtime_diagnosis_http_api_smoke PROPERTIES
                PASS_REGULAR_EXPRESSION "HTTP_DIAGNOSIS_RESTART_OK"
                TIMEOUT 90)
        else()
            message(WARNING
                "Official MCP Python SDK is unavailable; "
                "python_sdk_mcp_gateway_smoke will not be registered")
        endif()

        add_test(NAME diagnosis_http_api_smoke
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/smoke_diagnosis_api.py"
                --server-bin "$<TARGET_FILE:codefix_server>"
                --repo-root "${CMAKE_CURRENT_SOURCE_DIR}")
        set_tests_properties(diagnosis_http_api_smoke PROPERTIES
            PASS_REGULAR_EXPRESSION "HTTP_DIAGNOSIS_ASYNC_SSE_OK")

        # 阶段 33 对同一脚本替换传输二进制，直接约束路由、JSON、SSE 与重启契约不漂移。
        add_test(NAME drogon_diagnosis_http_api_smoke
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/smoke_diagnosis_api.py"
                --server-bin "$<TARGET_FILE:codefix_drogon_server>"
                --repo-root "${CMAKE_CURRENT_SOURCE_DIR}")
        set_tests_properties(drogon_diagnosis_http_api_smoke PROPERTIES
            PASS_REGULAR_EXPRESSION "HTTP_DIAGNOSIS_ASYNC_SSE_OK")

        add_test(NAME drogon_codebuild_http_api_smoke
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/smoke_dev_api.py"
                --server-bin "$<TARGET_FILE:codefix_drogon_server>"
                --repo-root "${CMAKE_CURRENT_SOURCE_DIR}"
                --port 0)
        set_tests_properties(drogon_codebuild_http_api_smoke PROPERTIES
            PASS_REGULAR_EXPRESSION "SMOKE_OK")

        add_test(NAME sqlite_crash_restart_smoke
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/scripts/smoke_sqlite_queue_recovery.py"
                --fixture-bin "$<TARGET_FILE:codefix_sqlite_diagnosis_runtime_smoke>")
        set_tests_properties(sqlite_crash_restart_smoke PROPERTIES
            PASS_REGULAR_EXPRESSION "SQLITE_CRASH_RESTART_OK")
    endif()

    add_test(NAME codefix_health COMMAND codefix_mvp health)
    add_test(NAME projectscanner_scan_sample
        COMMAND codefix_mvp scan "${CMAKE_CURRENT_SOURCE_DIR}/sample_project")
    set_tests_properties(projectscanner_scan_sample PROPERTIES
        PASS_REGULAR_EXPRESSION "project_type=cmake")
    add_test(NAME buildrunner_success_sample
        COMMAND codefix_mvp build
            "${CMAKE_CURRENT_SOURCE_DIR}/sample_project_ok"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/build-ok")
    set_tests_properties(buildrunner_success_sample PROPERTIES
        PASS_REGULAR_EXPRESSION "success=true")
    add_test(NAME buildrunner_failure_sample
        COMMAND codefix_mvp build
            "${CMAKE_CURRENT_SOURCE_DIR}/sample_project"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/build-fail")
    set_tests_properties(buildrunner_failure_sample PROPERTIES
        WILL_FAIL TRUE)
    add_test(NAME logparser_syntax_error
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/syntax_error.log")
    set_tests_properties(logparser_syntax_error PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=syntax_error")
    add_test(NAME logparser_missing_header
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/missing_header.log")
    set_tests_properties(logparser_missing_header PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=missing_header")
    add_test(NAME logparser_undeclared_identifier
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/undeclared_identifier.log")
    set_tests_properties(logparser_undeclared_identifier PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=undeclared_identifier")
    add_test(NAME logparser_type_error
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/type_error.log")
    set_tests_properties(logparser_type_error PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=type_error")
    add_test(NAME logparser_undefined_reference
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/undefined_reference.log")
    set_tests_properties(logparser_undefined_reference PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=undefined_reference")
    add_test(NAME logparser_cmake_error
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/cmake_error.log")
    set_tests_properties(logparser_cmake_error PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=cmake_error")
    add_test(NAME logparser_multiple_definition
        COMMAND codefix_mvp parse-log "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/logs/multiple_definition.log")
    set_tests_properties(logparser_multiple_definition PROPERTIES
        PASS_REGULAR_EXPRESSION "error.0.type=multiple_definition")
    add_test(NAME codecontext_read_sample
        COMMAND codefix_mvp context "${CMAKE_CURRENT_SOURCE_DIR}/sample_project" src/main.cpp 9 2)
    set_tests_properties(codecontext_read_sample PROPERTIES
        PASS_REGULAR_EXPRESSION "has_content=true")
    add_test(NAME codecontext_reject_traversal
        COMMAND codefix_mvp context "${CMAKE_CURRENT_SOURCE_DIR}/sample_project" ../README_DEV.md 1 2)
    set_tests_properties(codecontext_reject_traversal PROPERTIES
        WILL_FAIL TRUE)
    add_test(NAME agentservice_syntax_error
        COMMAND codefix_mvp diagnose-error syntax_error)
    set_tests_properties(agentservice_syntax_error PROPERTIES
        PASS_REGULAR_EXPRESSION "confidence=high")
    add_test(NAME agentservice_missing_header
        COMMAND codefix_mvp diagnose-error missing_header)
    set_tests_properties(agentservice_missing_header PROPERTIES
        PASS_REGULAR_EXPRESSION "target_include_directories")
    add_test(NAME agentservice_undeclared_identifier
        COMMAND codefix_mvp diagnose-error undeclared_identifier)
    set_tests_properties(agentservice_undeclared_identifier PROPERTIES
        PASS_REGULAR_EXPRESSION "namespace")
    add_test(NAME agentservice_type_error
        COMMAND codefix_mvp diagnose-error type_error)
    set_tests_properties(agentservice_type_error PROPERTIES
        PASS_REGULAR_EXPRESSION "incompatible type")
    add_test(NAME agentservice_undefined_reference
        COMMAND codefix_mvp diagnose-error undefined_reference)
    set_tests_properties(agentservice_undefined_reference PROPERTIES
        PASS_REGULAR_EXPRESSION "target_sources")
    add_test(NAME agentservice_multiple_definition
        COMMAND codefix_mvp diagnose-error multiple_definition)
    set_tests_properties(agentservice_multiple_definition PROPERTIES
        PASS_REGULAR_EXPRESSION "translation unit")
    add_test(NAME agentservice_cmake_error
        COMMAND codefix_mvp diagnose-error cmake_error)
    set_tests_properties(agentservice_cmake_error PROPERTIES
        PASS_REGULAR_EXPRESSION "CMakeLists.txt")
    add_test(NAME reportgenerator_demo
        COMMAND codefix_mvp report-demo "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/report-demo")
    set_tests_properties(reportgenerator_demo PROPERTIES
        PASS_REGULAR_EXPRESSION "report_sections=ok")
    add_test(NAME testgenerator_runner_flow
        COMMAND codefix_mvp test-flow
            "${CMAKE_CURRENT_SOURCE_DIR}/sample_project_ok"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test/test-flow")
    set_tests_properties(testgenerator_runner_flow PROPERTIES
        PASS_REGULAR_EXPRESSION "test_success=true")
    add_test(NAME filemanager_accept_safe_path COMMAND codefix_mvp path-check src/main.cpp)
    add_test(NAME filemanager_reject_traversal_path COMMAND codefix_mvp path-check ../escape.cpp)
    set_tests_properties(filemanager_reject_traversal_path PROPERTIES WILL_FAIL TRUE)
    add_test(NAME filemanager_prepare_workspace
        COMMAND codefix_mvp workspace ctest_project "${CMAKE_CURRENT_BINARY_DIR}/workspace-test")
    add_test(NAME filemanager_import_source
        COMMAND codefix_mvp import-source ctest_import
            "${CMAKE_CURRENT_SOURCE_DIR}/sample_project"
            "${CMAKE_CURRENT_BINARY_DIR}/workspace-test")
endif()
