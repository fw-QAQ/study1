window.CodeFixMock = {
  project: {
    id: 'sample_001',
    name: 'sample_project',
    sourcePath: '/srv/codefix/import/sample_project',
    workspace: '/var/lib/codefix/projects/sample_001'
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
      configure_command: "'cmake' '-S' '/srv/codefix/import/sample_project' '-B' '/var/lib/codefix/projects/sample_001/build-runtime/build'",
      build_command: "'cmake' '--build' '/var/lib/codefix/projects/sample_001/build-runtime/build'",
      configure_exit_code: 0,
      build_exit_code: 2,
      configure_timed_out: false,
      build_timed_out: false,
      success: false,
      configure_log_path: '/var/lib/codefix/projects/sample_001/build-runtime/logs/cmake-configure.log',
      build_log_path: '/var/lib/codefix/projects/sample_001/build-runtime/logs/cmake-build.log'
    },
    errors: [
      {
        file: '/srv/codefix/import/sample_project/src/main.cpp',
        line: 9,
        column: 54,
        level: 'error',
        error_type: 'syntax_error',
        message: "expected ';' before 'return'",
        raw_snippet: "/srv/codefix/import/sample_project/src/main.cpp:9:54: error: expected ';' before 'return'"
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
    report_url: '/api/projects/sample_001/report/markdown'
  },

  testFlow: {
    generation: {
      success: true,
      test_project_dir: '/var/lib/codefix/projects/test_001/generated-tests',
      test_source_path: '/var/lib/codefix/projects/test_001/generated-tests/generated_tests.cpp',
      cmake_lists_path: '/var/lib/codefix/projects/test_001/generated-tests/CMakeLists.txt',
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
      configure_log_path: '/var/lib/codefix/projects/test_001/test-runtime/logs/test-cmake-configure.log',
      build_log_path: '/var/lib/codefix/projects/test_001/test-runtime/logs/test-cmake-build.log',
      ctest_log_path: '/var/lib/codefix/projects/test_001/test-runtime/logs/ctest.log'
    }
  },

  reportMarkdown: [
    '# CodeFix-Agent MVP Diagnosis Report',
    '',
    '## Task Summary',
    '',
    '- report_version: 0.18.0',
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
  ].join('\n'),

  agent: {
    skills: [
      {
        skill_id: 'redis_oom_diagnosis',
        domain: 'redis',
        name: 'Redis OOM Diagnosis',
        description: '只读调查 Redis 内存压力',
        max_iterations: 3
      },
      {
        skill_id: 'code_build_diagnosis',
        domain: 'code_build',
        name: 'C++ Linker Diagnosis',
        description: '只读调查 undefined reference',
        max_iterations: 4
      }
    ],
    task: {
      task_id: 'agent-demo-001',
      domain: 'redis',
      skill_id: 'redis_oom_diagnosis',
      input_text: 'Redis 写入时报 OOM command not allowed，内存使用持续升高',
      context: { redis_target: 'redis-cache-01', host_target: 'redis-host-01' },
      status: 'succeeded',
      current_step_id: null,
      created_at: '2026-08-24T10:00:00Z',
      updated_at: '2026-08-24T10:00:03Z'
    },
    state: {
      task_id: 'agent-demo-001',
      goal: 'Redis 写入时报 OOM command not allowed，内存使用持续升高',
      current_domain: 'redis',
      current_skill_id: 'redis_oom_diagnosis',
      confirmed_facts: ['Redis 内存已接近 maxmemory，且 noeviction 阻止淘汰。'],
      open_questions: [],
      current_plan: null,
      current_action: {
        action_id: 'round-2', type: 'invoke_tool', tool_name: 'redis_config_get',
        input_args: {}, rationale: '确认淘汰策略', expected_evidence: ['maxmemory_policy']
      },
      current_tool_status: 'succeeded',
      current_tool_error: '',
      executed_actions: [
        { action_id: 'round-1', type: 'invoke_tool', tool_name: 'redis_info_memory', input_args: {}, rationale: '确认 Redis 内存使用', expected_evidence: ['used_memory'] },
        { action_id: 'round-2', type: 'invoke_tool', tool_name: 'redis_config_get', input_args: {}, rationale: '确认淘汰策略', expected_evidence: ['maxmemory_policy'] }
      ],
      observations: [
        { observation_id: 'O-1', action_id: 'round-1', evidence_ids: ['E-1'], summary: 'used_memory 接近 maxmemory' },
        { observation_id: 'O-2', action_id: 'round-2', evidence_ids: ['E-2'], summary: 'maxmemory-policy 为 noeviction' }
      ],
      verification_history: [
        { verification_id: 'V-2', round: 2, decision: 'sufficient_evidence', rationale: '正式根因已有同任务证据支持。', evidence_ids: ['E-1', 'E-2'], unanswered_questions: [] }
      ],
      knowledge_refs: [
        { reference_id: 'K-redis-oom', task_id: 'agent-demo-001', document_id: 'redis-oom', title: 'Redis OOM Runbook', section: '内存与淘汰策略', content_excerpt: '先确认 used_memory 与 maxmemory，再检查淘汰策略。', retrieval_score: 0.91 }
      ],
      current_hypotheses: [
        { hypothesis_id: 'H-redis-oom', task_id: 'agent-demo-001', statement: 'Redis maxmemory 已耗尽且策略为 noeviction。', supporting_evidence_refs: ['E-1', 'E-2'], conflicting_evidence_refs: [], score: 0.95, status: 'confirmed' }
      ],
      evidence_ids: ['E-1', 'E-2'],
      current_round: 2,
      max_rounds: 3,
      budget: { token_limit: null, tokens_used: 0, cost_limit_microunits: null, cost_used_microunits: 0, tool_call_limit: 3, tool_calls_used: 2 },
      status: 'completed',
      stop_reason: 'sufficient_evidence'
    },
    plan: {
      plan_id: 'agent-demo-001-agent-plan',
      task_id: 'agent-demo-001',
      revision: 2,
      steps: [
        { step_id: 'round-1', purpose: '确认 Redis 内存使用', tool_name: 'redis_info_memory', tool_args: {}, expected_evidence: ['used_memory'], status: 'succeeded' },
        { step_id: 'round-2', purpose: '确认淘汰策略', tool_name: 'redis_config_get', tool_args: {}, expected_evidence: ['maxmemory_policy'], status: 'succeeded' }
      ]
    },
    knowledge: {
      items: [
        { reference_id: 'K-redis-oom', title: 'Redis OOM Runbook', section: '内存与淘汰策略', content_excerpt: '先确认 used_memory 与 maxmemory，再检查淘汰策略。', retrieval_score: 0.91 }
      ]
    },
    tools: {
      items: [
        { tool_call_id: 'T-1', step_id: 'round-1', tool_name: 'redis_info_memory', output_summary: 'used_memory 接近 maxmemory', status: 'succeeded', risk_level: 'read_only', duration_ms: 8 },
        { tool_call_id: 'T-2', step_id: 'round-2', tool_name: 'redis_config_get', output_summary: 'maxmemory-policy 为 noeviction', status: 'succeeded', risk_level: 'read_only', duration_ms: 5 }
      ]
    },
    evidence: {
      items: [
        { evidence_id: 'E-1', tool_call_id: 'T-1', evidence_type: 'redis_memory', summary: 'used_memory 接近 maxmemory', content_ref: 'artifacts/redis-memory.json', observed_at: '2026-08-24T10:00:01Z', reliability: 0.95 },
        { evidence_id: 'E-2', tool_call_id: 'T-2', evidence_type: 'redis_config', summary: 'maxmemory-policy 为 noeviction', content_ref: 'artifacts/redis-policy.json', observed_at: '2026-08-24T10:00:02Z', reliability: 0.95 }
      ]
    },
    events: {
      items: [
        { event_id: 'EV-1', event_type: 'skill.routed', message: 'redis_oom_diagnosis selected', occurred_at: '2026-08-24T10:00:00Z' },
        { event_id: 'EV-2', event_type: 'evidence.added', message: 'E-1 added', occurred_at: '2026-08-24T10:00:01Z' },
        { event_id: 'EV-3', event_type: 'report.ready', message: 'report ready', occurred_at: '2026-08-24T10:00:03Z' }
      ]
    },
    report: {
      report_id: 'R-agent-demo-001',
      task_id: 'agent-demo-001',
      summary: 'Redis 内存达到上限且 noeviction 阻止写入。',
      root_causes: ['Redis maxmemory 已耗尽且策略为 noeviction。'],
      impact: '写请求失败并引发接口错误。',
      recommendations: ['由人工审批容量或淘汰策略调整。'],
      evidence_refs: ['E-1', 'E-2'],
      knowledge_refs: ['K-redis-oom'],
      limitations: ['Agent 未执行任何写操作。'],
      investigation_trail: ['round 1: redis_info_memory', 'round 2: redis_config_get'],
      stop_reason: 'sufficient_evidence',
      markdown_artifact_ref: 'agent-demo-001/report.md',
      created_at: '2026-08-24T10:00:03Z'
    },
    reportMarkdown: '# Agent 调查报告\n\n## Stop Reason\n\nsufficient_evidence\n\n<script>alert("不应执行")</script>'
  }
};
