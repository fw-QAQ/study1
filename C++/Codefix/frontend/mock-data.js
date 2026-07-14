window.CodeFixMock = {
  project: {
    id: 'sample_001',
    name: 'sample_project',
    sourcePath: '/home/zhilin/projects/codefix-agent/sample_project',
    workspace: '/home/zhilin/projects/codefix-agent/workspace/projects/sample_001'
  },

  scan: {
    project_type: 'cmake',
    source_files: 2,
    header_files: 1,
    has_cmake: true,
    has_makefile: false,
    has_main: true,
    has_tests: false,
    build_files: ['CMakeLists.txt'],
    source_paths: ['src/calculator.cpp', 'src/main.cpp'],
    header_paths: ['include/calculator.h'],
    main_files: ['src/main.cpp'],
    test_dirs: []
  },

  diagnosisRun: {
    progress: [
      '[1/5] scanning project',
      '[2/5] running cmake build',
      '[3/5] parsing build log',
      '[4/5] generating diagnoses',
      '[5/5] writing report'
    ],
    build: {
      builder: 'cmake',
      configure_command: "'cmake' '-S' '/home/zhilin/projects/codefix-agent/sample_project' '-B' '/home/zhilin/projects/codefix-agent/workspace/projects/sample_001/build'",
      build_command: "'cmake' '--build' '/home/zhilin/projects/codefix-agent/workspace/projects/sample_001/build'",
      configure_exit_code: 0,
      build_exit_code: 2,
      configure_timed_out: false,
      build_timed_out: false,
      success: false,
      configure_log_path: '/home/zhilin/projects/codefix-agent/workspace/projects/sample_001/logs/cmake-configure.log',
      build_log_path: '/home/zhilin/projects/codefix-agent/workspace/projects/sample_001/logs/cmake-build.log'
    },
    errors: [
      {
        file: '/home/zhilin/projects/codefix-agent/sample_project/src/main.cpp',
        line: 9,
        column: 54,
        level: 'error',
        error_type: 'syntax_error',
        message: "expected ';' before 'return'",
        raw_snippet: "/home/zhilin/projects/codefix-agent/sample_project/src/main.cpp:9:54: error: expected ';' before 'return'"
      }
    ],
    contexts: [
      {
        file: 'src/main.cpp',
        start_line: 1,
        end_line: 11,
        content: [
          '   1 | #include "calculator.h"',
          '   2 | ',
          '   3 | #include <iostream>',
          '   4 | ',
          '   5 | int main() {',
          '   6 |     // 这里故意漏掉分号，用来制造稳定、可复现的 syntax_error。',
          '   7 |     // 诊断闭环需要一个确定会失败的工程，才能验证日志采集、错误解析、',
          '   8 |     // 上下文读取和报告生成是否都真实工作。',
          '   9 |     std::cout << "1 + 2 = " << add(1, 2) << std::endl',
          '  10 |     return 0;',
          '  11 | }'
        ].join('\n')
      }
    ],
    diagnoses: [
      {
        error_reason: '编译器在 return 前发现语法不完整，通常是上一行缺少分号。',
        impact: '当前翻译单元无法继续编译，构建会在链接前停止。',
        fix_suggestion: '检查错误行和上一行，在 std::endl 后补上分号。',
        suggested_code: 'std::cout << "1 + 2 = " << add(1, 2) << std::endl;',
        test_suggestion: '修复后重新构建，再为 add 函数生成基础测试。',
        confidence: 'high'
      }
    ],
    report_path: '/home/zhilin/projects/codefix-agent/workspace/projects/sample_001/reports/diagnosis.md'
  },

  testFlow: {
    generation: {
      success: true,
      test_project_dir: '/home/zhilin/projects/codefix-agent/workspace/projects/test_001/generated-tests',
      test_source_path: '/home/zhilin/projects/codefix-agent/workspace/projects/test_001/generated-tests/generated_tests.cpp',
      cmake_lists_path: '/home/zhilin/projects/codefix-agent/workspace/projects/test_001/generated-tests/CMakeLists.txt',
      generated_functions: ['add'],
      message: 'generated CTest-compatible GoogleTest-style project'
    },
    run: {
      success: true,
      configure_exit_code: 0,
      build_exit_code: 0,
      ctest_exit_code: 0,
      total_tests: 1,
      passed_tests: 1,
      failed_tests: 0,
      configure_log_path: '/home/zhilin/projects/codefix-agent/workspace/projects/test_001/test-logs/test-cmake-configure.log',
      build_log_path: '/home/zhilin/projects/codefix-agent/workspace/projects/test_001/test-logs/test-cmake-build.log',
      ctest_log_path: '/home/zhilin/projects/codefix-agent/workspace/projects/test_001/test-logs/ctest.log'
    }
  },

  reportMarkdown: [
    '# CodeFix-Agent MVP Diagnosis Report',
    '',
    '## Task Summary',
    '',
    '- report_version: 0.10.0',
    '- build_success: false',
    '- parsed_errors: 1',
    '- diagnoses: 1',
    '',
    '## Build Evidence',
    '',
    '- builder: cmake',
    '- configure_exit_code: 0',
    '- build_exit_code: 2',
    '- success: false',
    '',
    '## Error Index',
    '',
    '| # | Type | Location | Confidence | Message |',
    '|---|------|----------|------------|---------|',
    "| 1 | syntax_error | src/main.cpp:9 | high | expected ';' before 'return' |",
    '',
    '## Recommended Next Steps',
    '',
    '- 先修复第一个高置信度语法错误。',
    '- 修复后重新运行构建。',
    '- 再运行测试生成和 CTest 验证。'
  ].join('\n')
};
