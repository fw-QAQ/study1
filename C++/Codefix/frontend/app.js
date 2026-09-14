(function () {
  const { createApp } = Vue;
  const defaultApiBase = window.location.protocol === 'http:' || window.location.protocol === 'https:'
    ? `${window.location.origin}/api`
    : 'http://127.0.0.1:8765/api';
  // Markdown 输出来自模型或诊断制品，关闭原始 HTML 后再渲染，避免把不可信文本解释成页面节点。
  const markdownRenderer = typeof window.markdownit === 'function'
    ? window.markdownit({ html: false, linkify: false, typographer: false, breaks: true })
    : null;

  const agentRootCauseLabels = Object.freeze({
    'H-redis-memory-pressure': 'Redis 内存压力与应用超时和 API 5xx 同时出现。',
    'H-eviction-disabled': 'Redis 达到 maxmemory 后无法淘汰键。',
    'H-host-memory-pressure': '宿主机可用内存不足，是当前容量风险因素。',
    'H-memory-fragmentation': 'Redis 内存分配器碎片是主要内存问题。',
    'H-dependency-degradation': '下游依赖响应异常，是接口 5xx 与超时的主要原因。',
    'H-service-instance-degradation': '部分服务实例不健康，正在造成接口失败。',
    'H-host-resource-pressure': '主机资源压力正在放大接口延迟与 5xx。',
    'H-lock-contention': '锁等待或长事务正在造成数据库查询延迟。',
    'H-connection-pool-pressure': '数据库连接接近容量上限，是当前延迟原因。',
    'H-missing-selective-index': '慢查询缺少有效的选择性覆盖索引。',
    'H-unresolved-symbol': '链接器报告了尚未解析的 C++ 符号。',
    'H-missing-target-linkage': '当前目标的 CMake 链接配置遗漏了所需库。',
    'H-symbol-signature-mismatch': '库中存在同族符号，但缺少完全匹配的 ABI 签名。'
  });

  const agentToolLabels = Object.freeze({
    redis_info_memory: 'Redis 内存信息检查',
    redis_config_get: 'Redis 淘汰策略检查',
    redis_slowlog_get: 'Redis 慢命令检查',
    app_log_search: '应用日志关联检查',
    host_memory_snapshot: '宿主机内存检查',
    http_probe: '接口可用性检查',
    dependency_status_check: '下游依赖健康检查',
    service_health_check: '服务实例健康检查',
    host_resource_snapshot: '主机资源检查',
    slow_query_log_read: '数据库慢查询日志检查',
    db_processlist_snapshot: '数据库会话与锁检查',
    db_explain_readonly: '只读执行计划检查',
    db_index_summary: '数据库索引摘要检查',
    build_log_parse: '链接错误解析',
    link_command_inspect: '链接命令检查',
    cmake_linkage_inspect: 'CMake 链接配置检查',
    symbol_manifest_inspect: '库符号与 ABI 检查'
  });

  const agentEvidenceLabels = Object.freeze({
    redis_info_memory: '已读取 Redis 内存使用、内存上限、淘汰数量和碎片率。',
    redis_config_get: '已读取 Redis 的 maxmemory 淘汰策略。',
    redis_slowlog_get: '已检查 Redis 慢命令记录。',
    app_log_search: '已检查应用超时与 API 5xx 的关联日志。',
    host_memory_snapshot: '已读取宿主机可用内存和交换区状态。',
    http_probe: '已确认接口状态码和响应延迟。',
    dependency_status_check: '已检查下游依赖状态和响应延迟。',
    service_health_check: '已检查服务实例的健康分布。',
    host_resource_snapshot: '已读取主机 CPU、内存和连接状态。',
    slow_query_log_read: '已确认慢查询次数、耗时和扫描行数。',
    db_processlist_snapshot: '已检查数据库连接、锁等待和长事务。',
    db_explain_readonly: '已读取固定参数化查询的只读执行计划。',
    db_index_summary: '已读取目标表的索引摘要和覆盖情况。',
    build_log_parse: '已解析链接错误并提取未解析符号。',
    link_command_inspect: '已检查目标的实际链接命令和所需库。',
    cmake_linkage_inspect: '已检查 CMake 目标的链接库配置。',
    symbol_manifest_inspect: '已检查库中的符号族和 ABI 签名。'
  });

  const demoPackageTopLevelFields = Object.freeze([
    'case_id', 'incident', 'package_type', 'schema_version', 'summary', 'title'
  ]);
  const demoPackageIncidentFields = Object.freeze(['context', 'goal']);

  function utf8Length(value) {
    return new TextEncoder().encode(value).length;
  }

  function hasExactFields(value, expected) {
    return value && !Array.isArray(value) && typeof value === 'object' &&
      Object.keys(value).sort().join('\u0000') === [...expected].sort().join('\u0000');
  }

  function requireDemoString(value, label, maximumBytes) {
    if (typeof value !== 'string' || !value.trim()) {
      throw new Error(`${label}必须是非空字符串。`);
    }
    if (utf8Length(value) > maximumBytes) {
      throw new Error(`${label}超过 ${maximumBytes} UTF-8 bytes。`);
    }
    return value;
  }

  // validateDemoPackage 只接受 Demo 1-A 的公开输入字段；
  // 前端负责改善文件选择体验，正式 Agent API 仍负责最终任务合同与领域路由。
  function validateDemoPackage(value, fileName, fileSize) {
    if (typeof fileName !== 'string' || !fileName.endsWith('.codefix-demo.json')) {
      throw new Error('请选择 .codefix-demo.json 演示文件。');
    }
    if (!Number.isInteger(fileSize) || fileSize <= 0 || fileSize > 64 * 1024) {
      throw new Error('演示文件必须大于 0 且不超过 64 KiB。');
    }
    if (!hasExactFields(value, demoPackageTopLevelFields)) {
      throw new Error('演示文件顶层字段不符合合同。');
    }
    if (value.schema_version !== 1 || value.package_type !== 'codefix_incident_demo') {
      throw new Error('演示文件版本或类型不受支持。');
    }
    const caseId = requireDemoString(value.case_id, 'case_id', 64);
    if (!/^[a-z0-9](?:[a-z0-9-]{0,62}[a-z0-9])?$/.test(caseId)) {
      throw new Error('case_id 格式无效。');
    }
    requireDemoString(value.title, 'title', 128);
    requireDemoString(value.summary, 'summary', 512);
    if (!hasExactFields(value.incident, demoPackageIncidentFields)) {
      throw new Error('incident 字段不符合合同。');
    }
    requireDemoString(value.incident.goal, 'incident.goal', 8192);
    const context = value.incident.context;
    if (!context || Array.isArray(context) || typeof context !== 'object') {
      throw new Error('incident.context 必须是对象。');
    }
    const entries = Object.entries(context);
    if (entries.length < 1 || entries.length > 16) {
      throw new Error('incident.context 必须包含 1 到 16 个条目。');
    }
    entries.forEach(([key, item]) => {
      if (!/^[a-z][a-z0-9_]{0,63}$/.test(key) || key === 'codefix_agent_runtime') {
        throw new Error(`incident.context 包含无效或保留字段：${key}`);
      }
      requireDemoString(item, `incident.context.${key}`, 512);
    });
    return value;
  }

  function renderMarkdown(source) {
    return markdownRenderer && source ? markdownRenderer.render(source) : '';
  }

  // userFacingRootCause 只翻译已知的正式根因 ID；未知内容原样回退，避免前端重新解释 RCA。
  function userFacingRootCause(hypothesisId, statement) {
    return agentRootCauseLabels[hypothesisId] || statement;
  }

  // userFacingEvidence 只调整已绑定证据的首屏文案，原始摘要、ID 和工具名仍由专业详情保留。
  function userFacingEvidence(evidence) {
    const toolName = evidence.tool_name || '';
    const mockSummary = `mock observation collected by ${toolName}`;
    return {
      ...evidence,
      display_summary: evidence.summary === mockSummary
        ? (agentEvidenceLabels[toolName] || evidence.summary)
        : evidence.summary,
      source_label: agentToolLabels[toolName] || '已完成只读证据检查',
      source_ref: evidence.content_ref || evidence.tool_call_id || '已持久化 RuntimeEvidence',
      reliability_label: evidence.reliability === undefined ? '未提供' : String(evidence.reliability)
    };
  }

  function userFacingTool(toolName) {
    return agentToolLabels[toolName] || toolName || '只读检查';
  }

  function processStatusLabel(status) {
    return {
      completed: '已完成',
      running: '进行中',
      pending: '等待中',
      failed: '失败'
    }[status] || status;
  }

  // createWorkbenchApp 创建 CodeFix-Agent 的轻量 Vue 工作台。
  // 第一版把状态和事件集中在一个入口里，是为了让学习者先看清楚“页面状态 -> 用户动作 -> API 边界 -> 展示结果”的完整链路。
  function createWorkbenchApp() {
    return createApp({
      data() {
        return {
          workspaceView: 'agent',
          connectionSettingsOpen: false,
          backendMode: 'api',
          apiBase: defaultApiBase,
          currentStage: '未导入',
          loading: false,
          activeAction: '',
          errorMessage: '',
          backendHealth: null,
          projectForm: {
            name: 'sample_project',
            sourcePath: '/srv/codefix/import/sample_project'
          },
          project: null,
          scan: null,
          build: null,
          errors: [],
          selectedErrorIndex: 0,
          contexts: [],
          diagnoses: [],
          progressLog: [],
          testGeneration: null,
          testRun: null,
          reportUrl: '',
          reportMarkdown: '',
          markdownAvailable: markdownRenderer !== null,
          modelResult: null,
          agentForm: {
            taskId: `agent-ui-${Date.now()}`,
            goal: '',
            contextText: '{}'
          },
          demoPackage: null,
          demoFileName: '',
          demoFileError: '',
          demoFileSelectionVersion: 0,
          agentLookupTaskId: '',
          agentSkills: [],
          agentTask: null,
          agentState: null,
          agentPlan: null,
          agentKnowledge: [],
          agentTools: [],
          agentEvidence: [],
          agentEvents: [],
          agentReport: null,
          agentReportMarkdown: '',
          agentCanonicalReportMarkdown: '',
          agentReportLocalizationStatus: '等待中文报告',
          agentStream: null,
          agentStreamState: '未连接',
          agentRefreshing: false,
          agentRefreshPending: false
        };
      },

      computed: {
        selectedError() {
          return this.errors[this.selectedErrorIndex] || null;
        },

        selectedContext() {
          return this.contexts[this.selectedErrorIndex] || null;
        },

        selectedDiagnosis() {
          return this.diagnoses[this.selectedErrorIndex] || null;
        },

        // selectedSourceLines 只把后端源码上下文拆成显示片段；错误行列仍完全来自当前 Error。
        selectedSourceLines() {
          if (!this.selectedContext?.content) return [];
          const errorLine = Number(this.selectedError?.line);
          const errorColumn = Math.max(1, Number(this.selectedError?.column) || 1);
          return String(this.selectedContext.content).split('\n').map((rawLine, index) => {
            const match = rawLine.match(/^\s*(\d+)\s*\| ?(.*)$/);
            const lineNumber = match ? Number(match[1]) : Number(this.selectedContext.start_line || 1) + index;
            const content = match ? match[2] : rawLine;
            const isError = lineNumber === errorLine;
            const markerIndex = isError ? Math.min(errorColumn - 1, content.length) : 0;
            return {
              lineNumber,
              content,
              isError,
              beforeError: isError ? content.slice(0, markerIndex) : content,
              errorToken: isError ? (content.slice(markerIndex, markerIndex + 1) || ' ') : '',
              afterError: isError ? content.slice(markerIndex + 1) : ''
            };
          });
        },

        // modelDiagnosticPrompt 自动汇总当前错误、源码和 Rule diagnosis，并把模型限定在非证据复核职责内。
        modelDiagnosticPrompt() {
          if (!this.selectedError && !this.selectedContext && !this.selectedDiagnosis) return '';
          const error = this.selectedError || {};
          const diagnosis = this.selectedDiagnosis || {};
          return [
            '你是 CodeFix-Agent 的 AI 诊断复核助手。以下内容由前端从当前工程诊断结果自动汇总。',
            '你的回答仅是 AI 辅助建议，不是 RuntimeEvidence，也不得改写或提升为正式根因。',
            '请严格使用以下五个 Markdown 二级标题输出：最可能根因、判断依据、因果解释、其他可能性、建议操作。',
            '对不确定内容明确说明需要验证，不要声称已经执行工具、修改代码或完成测试。',
            '',
            '## 当前错误',
            `类型：${error.error_type || '未提供'}`,
            `位置：${error.file || this.selectedContext?.file || '未提供'}:${error.line || '-'}:${error.column || '-'}`,
            `级别：${error.level || '未提供'}`,
            `消息：${error.message || '未提供'}`,
            `原始片段：${error.raw_snippet || '未提供'}`,
            '',
            '## 源码上下文',
            String(this.selectedContext?.content || '未提供').slice(0, 4800),
            '',
            '## 已有 Rule diagnosis（待模型复核，不等于 RuntimeEvidence）',
            `原因：${diagnosis.error_reason || '未提供'}`,
            `影响：${diagnosis.impact || '未提供'}`,
            `修复建议：${diagnosis.fix_suggestion || '未提供'}`,
            `建议代码：${diagnosis.suggested_code || '未提供'}`,
            `测试建议：${diagnosis.test_suggestion || '未提供'}`,
            `规则置信度：${diagnosis.confidence || '未提供'}`
          ].join('\n').slice(0, 8192);
        },

        generatedFunctions() {
          return this.testGeneration ? this.testGeneration.generated_functions : [];
        },

        modelAnalysisHtml() {
          return renderMarkdown(this.modelResult ? this.modelResult.analysis : '');
        },

        reportHtml() {
          return renderMarkdown(this.reportMarkdown);
        },

        agentReportHtml() {
          return renderMarkdown(this.agentReportMarkdown);
        },

        agentCanonicalReportHtml() {
          return renderMarkdown(this.agentCanonicalReportMarkdown);
        },

        selectedAgentSkill() {
          if (!this.agentTask) {
            return null;
          }
          return this.agentSkills.find((skill) => skill.skill_id === this.agentTask.skill_id) || null;
        },

        agentExecutedRounds() {
          return this.agentState ? this.agentState.current_round : this.agentTools.length;
        },

        agentMaxRounds() {
          return this.agentState
            ? this.agentState.max_rounds
            : (this.selectedAgentSkill ? this.selectedAgentSkill.max_iterations : 0);
        },

        agentRemainingRounds() {
          return Math.max(0, this.agentMaxRounds - this.agentExecutedRounds);
        },

        agentTerminal() {
          return this.agentTask && ['succeeded', 'failed'].includes(this.agentTask.status);
        },

        // Planner 审计只投影 AgentState 中的持久化决策记录；模型候选不会被提升为 RuntimeEvidence。
        agentPlannerAudits() {
          return this.agentState?.planner_history || [];
        },

        agentPlannerAuditView() {
          const modeLabels = {
            rule_only: 'Rule-Only',
            shadow: '模型影子评估',
            primary_with_rule_fallback: '模型主规划 + Rule 回退'
          };
          const originLabels = {
            rule: 'Rule 生效',
            model: '模型生效',
            rule_fallback: '模型失败，Rule 回退',
            none: '未形成有效动作'
          };
          const comparisonLabels = {
            equivalent: '与 Rule 一致',
            different: '与 Rule 不同',
            model_rejected: '模型候选被拒绝',
            not_compared: '未比较'
          };
          const rejectionLabels = {
            none: '',
            malformed_json: 'JSON 格式不符合合同',
            missing_required_field: '缺少必填字段',
            unknown_field: '包含合同外字段',
            invalid_schema_version: 'Schema 版本不受支持',
            invalid_decision_type: '决策类型不受支持',
            unavailable_tool: '选择了不可用或非只读工具',
            host_bound_args_not_empty: '模型尝试覆盖宿主绑定参数',
            unknown_argument: '包含未知工具参数',
            missing_argument: '缺少必填工具参数',
            invalid_argument_value: '工具参数值不符合约束',
            unknown_knowledge_reference: '引用了未知知识条目',
            duplicate_knowledge_reference: '重复引用知识条目',
            response_size_violation: '模型响应为空或超过大小限制',
            candidate_validation_rejected: '候选未通过运行时二次校验',
            unknown_contract_violation: '其他合同约束未通过'
          };
          return this.agentPlannerAudits.map((audit) => ({
            ...audit,
            mode_label: modeLabels[audit.mode] || audit.mode,
            origin_label: originLabels[audit.effective_origin] || audit.effective_origin,
            comparison_label: comparisonLabels[audit.comparison] || audit.comparison,
            rejection_label: rejectionLabels[audit.rejection_category] || '',
            tone: audit.effective_origin === 'model'
              ? 'model'
              : (audit.effective_origin === 'rule_fallback' ? 'fallback' : 'rule')
          }));
        },

        agentPlannerSummary() {
          if (!this.agentPlannerAudits.length) {
            return '等待 Planner 形成本轮受控决策';
          }
          const modelAttempts = this.agentPlannerAudits.filter((item) => item.model_attempted).length;
          const modelEffective = this.agentPlannerAudits.filter((item) => item.effective_origin === 'model').length;
          const fallbacks = this.agentPlannerAudits.filter((item) => item.fallback_used).length;
          return `${this.agentPlannerAudits.length} 轮审计 · 模型尝试 ${modelAttempts} 次 · 模型生效 ${modelEffective} 次 · Rule 回退 ${fallbacks} 次`;
        },

        // agentProcessSteps 只根据路由结果、RAG 引用、持久化 ToolCall、AgentState 和正式报告生成时间线；
        // TaskEvent 仍只是刷新信号，不能在默认页面冒充工具调用或证据。
        agentProcessSteps() {
          if (!this.agentTask) {
            return [];
          }
          const steps = [];
          const routed = Boolean(this.agentTask.skill_id);
          steps.push({
            key: 'route',
            status: routed ? 'completed' : 'running',
            phase: '识别问题',
            title: routed ? '已选择适合的诊断能力' : '正在识别故障类型',
            detail: routed
              ? `已进入 ${this.selectedAgentSkill?.name || '受控只读调查'}。`
              : '正在根据问题描述匹配可用的诊断能力。'
          });

          const knowledgeReady = this.agentKnowledge.length > 0;
          steps.push({
            key: 'knowledge',
            status: knowledgeReady ? 'completed' : (routed ? 'running' : 'pending'),
            phase: '检索知识',
            title: knowledgeReady ? '已找到相关排障知识' : '正在检索相关排障知识',
            detail: knowledgeReady
              ? `已取得 ${this.agentKnowledge.length} 条作用域内参考，参考知识只指导检查方向。`
              : '等待与当前故障类型匹配的知识引用。'
          });

          const observations = this.agentObservations;
          this.agentTools.forEach((tool, index) => {
            const plannerAudit = this.agentPlannerAuditView[index];
            if (plannerAudit) {
              steps.push({
                key: `planner-${plannerAudit.audit_id}`,
                status: plannerAudit.effective_origin === 'none' ? 'failed' : 'completed',
                phase: `规划动作 · 第 ${plannerAudit.round} 轮`,
                title: plannerAudit.origin_label,
                detail: `${plannerAudit.mode_label}；${plannerAudit.comparison_label}${plannerAudit.rejection_label ? `（${plannerAudit.rejection_label}）` : ''}。候选仅用于选择下一项只读检查，不是故障证据。`
              });
            }
            const observation = observations.find((item) =>
              item.tool_call_id === tool.tool_call_id ||
              (!item.tool_call_id && item.tool_name === tool.tool_name)
            );
            const projection = observation ? userFacingEvidence(observation) : null;
            const status = tool.status === 'succeeded'
              ? 'completed'
              : (tool.status === 'failed' ? 'failed' : 'running');
            steps.push({
              key: `tool-${tool.tool_call_id}`,
              status,
              phase: `只读检查 · 第 ${index + 1} 轮`,
              title: userFacingTool(tool.tool_name),
              detail: projection?.display_summary ||
                (status === 'running' ? '正在等待只读工具返回。' :
                  (tool.error_message || '工具调用已结束，等待证据绑定。'))
            });
          });

          this.agentPlannerAuditView.slice(this.agentTools.length).forEach((plannerAudit) => {
            steps.push({
              key: `planner-${plannerAudit.audit_id}`,
              status: plannerAudit.effective_origin === 'none' ? 'failed' : 'completed',
              phase: `规划动作 · 第 ${plannerAudit.round} 轮`,
              title: plannerAudit.origin_label,
              detail: `${plannerAudit.mode_label}；${plannerAudit.comparison_label}${plannerAudit.rejection_label ? `（${plannerAudit.rejection_label}）` : ''}。候选仅用于选择下一项只读检查，不是故障证据。`
            });
          });

          const currentAction = this.agentState?.current_action;
          const currentPersisted = currentAction && this.agentTools.some(
            (tool) => tool.step_id === currentAction.action_id
          );
          if (currentAction && !currentPersisted &&
              ['pending', 'running'].includes(this.agentState.current_tool_status)) {
            steps.push({
              key: `active-${currentAction.action_id}`,
              status: 'running',
              phase: `只读检查 · 第 ${this.agentExecutedRounds || 1} 轮`,
              title: userFacingTool(currentAction.tool_name),
              detail: '正在执行允许范围内的只读检查。'
            });
          }

          const verificationCount = this.agentState?.verification_history?.length || 0;
          const verifying = this.agentState?.status === 'verifying';
          if (verificationCount > 0 || verifying || this.agentTerminal) {
            steps.push({
              key: 'verification',
              status: verifying ? 'running' : (verificationCount > 0 ? 'completed' : 'pending'),
              phase: '分析证据',
              title: verifying ? '正在校验证据是否足够' : '已完成根因与证据校验',
              detail: verificationCount > 0
                ? `已完成 ${verificationCount} 轮正式证据充分性判断。`
                : '不会把知识引用、进度消息或模型文字当作运行时证据。'
            });
          }

          if (this.agentReport || this.agentTerminal ||
              this.agentState?.status === 'completed') {
            steps.push({
              key: 'report',
              status: this.agentReport ? 'completed' : 'running',
              phase: '生成报告',
              title: this.agentReport ? '诊断报告已生成' : '正在生成证据链报告',
              detail: this.agentReport
                ? '报告包含正式结论、关键证据、调查轨迹和限制说明。'
                : '等待正式报告进入持久化存储。'
            });
          }
          return steps.map((step) => ({
            ...step,
            status_label: processStatusLabel(step.status)
          }));
        },

        agentPlanRevision() {
          return this.agentState?.current_plan?.revision || this.agentPlan?.revision || '-';
        },

        // agentPlanSteps 只投影结构化 AgentState/DiagnosisPlan，不从事件文案或 Markdown 猜测计划。
        agentPlanSteps() {
          if (this.agentState?.current_plan?.steps?.length) {
            return this.agentState.current_plan.steps.map((step) => ({
              step_id: step.step_id,
              purpose: step.question,
              tool_name: '',
              expected_evidence: step.expected_evidence || [],
              status: step.status
            }));
          }
          if (this.agentState) {
            const steps = (this.agentState.executed_actions || []).map((action) => ({
              step_id: action.action_id,
              purpose: action.rationale,
              tool_name: action.tool_name,
              expected_evidence: action.expected_evidence || [],
              status: 'completed'
            }));
            const current = this.agentState.current_action;
            if (current && !steps.some((step) => step.step_id === current.action_id)) {
              steps.push({
                step_id: current.action_id,
                purpose: current.rationale,
                tool_name: current.tool_name,
                expected_evidence: current.expected_evidence || [],
                status: this.agentState.current_tool_status
              });
            }
            return steps;
          }
          return this.agentPlan?.steps || [];
        },

        agentCurrentAction() {
          return this.agentState?.current_action || null;
        },

        agentLiveKnowledge() {
          return this.agentState ? (this.agentState.knowledge_refs || []) : this.agentKnowledge;
        },

        agentVerifierRecord() {
          const history = this.agentState?.verification_history || [];
          return history.length ? history[history.length - 1] : null;
        },

        agentStopReason() {
          return this.agentState?.stop_reason && this.agentState.stop_reason !== 'none'
            ? this.agentState.stop_reason
            : (this.agentReport?.stop_reason || '尚未停止');
        },

        // agentStopReasonText 只把结构化停止枚举翻译为用户文案，不从事件或报告 Markdown 推导新语义。
        agentStopReasonText() {
          const labels = {
            sufficient_evidence: '证据充分',
            insufficient_evidence: '证据不足',
            conflicting_evidence: '证据存在冲突',
            budget_exceeded: '调查预算已用完',
            max_rounds_reached: '达到调查轮次上限',
            tool_unavailable: '所需只读工具不可用',
            policy_rejected: '安全策略拒绝了动作',
            no_useful_action: '没有更多安全且有价值的动作',
            failed: '调查执行失败',
            '尚未停止': '调查进行中'
          };
          return labels[this.agentStopReason] || this.agentStopReason;
        },

        // agentResultView 把权威任务/报告状态投影为结果首屏；没有正式 root_causes 时必须明确克制。
        agentResultView() {
          if (!this.agentTerminal) {
            return {
              tone: 'running',
              status: '调查进行中',
              title: 'Agent 正在调查',
              summary: this.agentCurrentAction?.rationale || '正在路由问题并准备下一项只读检查。'
            };
          }
          if (this.agentTask.status === 'failed') {
            return {
              tone: 'bad',
              status: '调查未完成',
              title: 'Agent 未能完成这次调查',
              summary: this.agentTask.error_message || this.agentState?.current_tool_error || '调查链路失败关闭，没有生成未经证实的结论。'
            };
          }
          if (this.agentFormalRootCauses.length) {
            return {
              tone: 'good',
              status: '调查完成',
              title: '已找到有证据支持的结论',
              summary: '只读调查与证据校验已完成；正式根因在下方红色故障卡中单独呈现。'
            };
          }
          return {
            tone: 'cautious',
            status: '调查完成',
            title: '暂未确认根因',
            summary: this.agentVerifierRecord?.rationale || '现有证据不足以确认根因，Agent 没有强行给出答案。'
          };
        },

        // agentFormalRootCauses 兼容 Report 返回根因 ID 或陈述文本，并始终回连 RootCauseAnalyzer 假设。
        agentFormalRootCauses() {
          const hypotheses = this.agentState?.current_hypotheses || [];
          return (this.agentReport?.root_causes || []).map((rootCause) => {
            const hypothesis = hypotheses.find((item) =>
              item.hypothesis_id === rootCause || item.statement === rootCause
            );
            return {
              hypothesis_id: hypothesis?.hypothesis_id || rootCause,
              statement: hypothesis?.statement || rootCause,
              display_statement: userFacingRootCause(
                hypothesis?.hypothesis_id || rootCause,
                hypothesis?.statement || rootCause
              )
            };
          });
        },

        // agentKeyEvidence 优先展示正式根因的 supporting_evidence_refs，再回退到报告或状态证据引用。
        // 这里不读取 TaskEvent、RAG 或模型文本，确保“关键证据”仍能回溯到本任务 RuntimeEvidence。
        agentKeyEvidence() {
          const byId = new Map(this.agentObservations.map((item) => [item.evidence_id, item]));
          const supportingIds = [...this.agentRootCauseSupportingEvidenceIds];
          const preferredIds = supportingIds.length
            ? supportingIds
            : (this.agentReport?.evidence_refs?.length
                ? this.agentReport.evidence_refs
                : (this.agentState?.evidence_ids || []));
          const preferred = preferredIds.map((evidenceId) => byId.get(evidenceId)).filter(Boolean);
          const candidates = preferred.length ? preferred : [...this.agentObservations].reverse();
          return candidates.slice(0, 3);
        },

        // agentKeyEvidenceView 只生成面向普通用户的文案投影，不改变证据选择和引用顺序。
        agentKeyEvidenceView() {
          const supportingIds = this.agentRootCauseSupportingEvidenceIds;
          return this.agentKeyEvidence.map((evidence) => ({
            ...userFacingEvidence(evidence),
            is_root_cause_support: supportingIds.has(evidence.evidence_id)
          }));
        },

        // 只有正式根因假设显式引用的 supporting_evidence_refs 才获得红色根因证据语义。
        agentRootCauseSupportingEvidenceIds() {
          const reportCauses = new Set(this.agentReport?.root_causes || []);
          const ids = (this.agentState?.current_hypotheses || [])
            .filter((item) => reportCauses.has(item.hypothesis_id) || reportCauses.has(item.statement))
            .flatMap((item) => item.supporting_evidence_refs || []);
          return new Set(ids);
        },

        agentPlanEvents() {
          return this.agentEvents.filter((event) => event.event_type === 'agent.plan.revised');
        },

        agentFormalHypotheses() {
          if (!this.agentState) {
            return [];
          }
          if (this.agentState.current_hypotheses?.length) {
            return this.agentState.current_hypotheses;
          }
          return [
            ...(this.agentState.confirmed_facts || []).map((statement) => ({ statement, status: 'confirmed' })),
            ...(this.agentState.open_questions || []).map((statement) => ({ statement, status: 'open' }))
          ];
        },

        // Observation 的显示文本只能取自同任务 RuntimeEvidence；工具摘要和事件消息不在这里升级为事实。
        agentObservations() {
          const toolById = new Map(this.agentTools.map((tool) => [tool.tool_call_id, tool]));
          const evidenceById = new Map(this.agentEvidence.map((evidence) => [evidence.evidence_id, evidence]));
          if (this.agentState?.observations?.length) {
            return this.agentState.observations.flatMap((observation) =>
              (observation.evidence_ids || []).map((evidenceId) => {
                const evidence = evidenceById.get(evidenceId) || {};
                const tool = toolById.get(evidence.tool_call_id) || {};
                return {
                  ...evidence,
                  evidence_id: evidenceId,
                  observation_id: observation.observation_id,
                  action_id: observation.action_id,
                  summary: observation.summary,
                  tool_name: tool.tool_name || this.agentState.current_action?.tool_name || '已绑定只读工具'
                };
              })
            );
          }
          return this.agentEvidence.map((evidence) => ({
            ...evidence,
            tool_name: toolById.get(evidence.tool_call_id)?.tool_name || '未知工具'
          }));
        },

        backendStatusText() {
          if (!this.backendHealth) {
            return '后端未检查';
          }
          return this.backendHealth.status === 'ok' && this.backendHealth.codefix_bin_exists !== false
            ? '后端已连接'
            : '后端不可用';
        },

        backendStatusClass() {
          if (!this.backendHealth) {
            return '';
          }
          return this.backendHealth.status === 'ok' && this.backendHealth.codefix_bin_exists !== false
            ? 'good'
            : 'bad';
        },

        // evidenceItems 汇总工程运行制品；这些路径用于复现和审计，但不会在前端被提升为 RuntimeEvidence。
        evidenceItems() {
          const items = [];
          if (this.backendHealth) {
            items.push({
              stage: '后端',
              name: 'codefix_mvp',
              status: this.backendHealth.codefix_bin_exists !== false ? '可用' : '缺失',
              tone: this.backendHealth.codefix_bin_exists !== false ? 'good' : 'bad',
              value: this.backendHealth.codefix_bin || '-'
            });
            items.push({
              stage: '后端',
              name: 'workspace_root',
              status: '目录',
              tone: 'neutral',
              value: this.backendHealth.workspace_root || '-'
            });
          }

          if (this.project) {
            items.push({
              stage: '导入',
              name: '项目 workspace',
              status: this.project.id,
              tone: 'neutral',
              value: this.project.workspace || '-'
            });
            items.push({
              stage: '导入',
              name: '源码目录',
              status: this.project.name,
              tone: 'neutral',
              value: this.project.sourcePath || '-'
            });
          }

          if (this.build) {
            items.push({
              stage: '构建',
              name: 'configure 日志',
              status: `exit ${this.build.configure_exit_code}`,
              tone: this.build.configure_exit_code === 0 ? 'good' : 'bad',
              value: this.build.configure_log_path || '-'
            });
            items.push({
              stage: '构建',
              name: 'build 日志',
              status: `exit ${this.build.build_exit_code}`,
              tone: this.build.success ? 'good' : 'bad',
              value: this.build.build_log_path || '-'
            });
          }

          if (this.reportUrl) {
            items.push({
              stage: '报告',
              name: 'diagnosis.md',
              status: this.reportMarkdown ? '已读取' : '已生成',
              tone: 'good',
              value: this.reportUrl
            });
          }

          if (this.testGeneration) {
            items.push({
              stage: '测试',
              name: '生成测试工程',
              status: this.testGeneration.success ? '生成成功' : '生成失败',
              tone: this.testGeneration.success ? 'good' : 'bad',
              value: this.testGeneration.test_project_dir || '-'
            });
            items.push({
              stage: '测试',
              name: '测试源码',
              status: `${this.generatedFunctions.length} 个函数`,
              tone: 'neutral',
              value: this.testGeneration.test_source_path || '-'
            });
          }

          if (this.testRun) {
            items.push({
              stage: '测试',
              name: 'CTest 日志',
              status: `${this.testRun.passed_tests}/${this.testRun.total_tests} 通过`,
              tone: this.testRun.success ? 'good' : 'bad',
              value: this.testRun.ctest_log_path || '-'
            });
          }

          return items;
        }
      },

      mounted() {
        this.checkBackendHealth();
        this.loadAgentSkills();
      },

      beforeUnmount() {
        this.closeAgentStream();
      },

      methods: {
        // setWorkspaceView 只切换页面的信息层级，默认让用户从 Agent 任务进入，同时完整保留工程工具。
        // 视图选择属于前端展示责任，不应改变后端任务、证据或安全策略。
        setWorkspaceView(view) {
          if (view === 'agent' || view === 'engineering') {
            this.workspaceView = view;
          }
        },

        // onWorkspaceTabKeydown 实现 ARIA tabs 的方向键、Home 与 End 语义。
        // 键盘焦点只在展示层移动，不能借此创建任务或改变任何后端调查状态。
        onWorkspaceTabKeydown(event) {
          const views = ['agent', 'engineering'];
          const currentIndex = views.indexOf(this.workspaceView);
          let nextView = '';

          if (event.key === 'ArrowRight' || event.key === 'ArrowDown') {
            nextView = views[(currentIndex + 1) % views.length];
          } else if (event.key === 'ArrowLeft' || event.key === 'ArrowUp') {
            nextView = views[(currentIndex - 1 + views.length) % views.length];
          } else if (event.key === 'Home') {
            nextView = views[0];
          } else if (event.key === 'End') {
            nextView = views[views.length - 1];
          }

          if (!nextView) {
            return;
          }

          event.preventDefault();
          this.setWorkspaceView(nextView);
          this.$nextTick(() => {
            document.getElementById(`${nextView}-tab`)?.focus();
          });
        },

        // toggleConnectionSettings 把低频环境配置收进按需展开区域，减少默认页面的工程噪声。
        toggleConnectionSettings() {
          this.connectionSettingsOpen = !this.connectionSettingsOpen;
        },

        // apiOptions 统一生成传给 API 层的后端配置。
        // 把模式和地址集中在这里，是为了让页面方法继续只表达业务动作，后续替换真实 HTTP 服务时不扩散配置细节。
        apiOptions() {
          return {
            mode: this.backendMode,
            apiBase: this.apiBase
          };
        },

        // runAction 统一处理按钮动作的 loading、错误消息和动作名称。
        // 这样每个业务方法只写自己的流程，不重复写 try/catch/finally，页面状态也更一致。
        async runAction(name, action) {
          this.loading = true;
          this.activeAction = name;
          this.errorMessage = '';
          try {
            await action();
          } catch (error) {
            this.errorMessage = error instanceof Error ? error.message : String(error);
          } finally {
            this.loading = false;
            this.activeAction = '';
          }
        },

        // checkBackendHealth 主动检查 API bridge 和 codefix_mvp 是否可用。
        // 把这个动作做成页面上的显式步骤，是为了让演示时先确认后端环境，再进入导入、扫描和诊断流程。
        async checkBackendHealth() {
          await this.runAction('检查后端连接', async () => {
            this.backendHealth = await window.CodeFixApi.checkHealth(this.apiOptions());
          });
        },

        // importProject 只把表单数据交给 API 层。
        // 前端不关心后端最终是上传 zip、复制目录还是创建 workspace，保持前后端分离边界。
        async importProject() {
          await this.runAction('导入项目', async () => {
            this.project = await window.CodeFixApi.importProject(
              {
                name: this.projectForm.name,
                sourcePath: this.projectForm.sourcePath
              },
              this.apiOptions()
            );
            this.currentStage = '已导入';
            this.scan = null;
            this.build = null;
            this.errors = [];
            this.contexts = [];
            this.diagnoses = [];
            this.testGeneration = null;
            this.testRun = null;
            this.reportMarkdown = '';
            this.reportUrl = '';
          });
        },

        // scanProject 调用扫描 API 并保存 ProjectScan。
        // 页面只展示结构化字段，扫描算法仍然留在后端 ProjectScanner 模块里。
        async scanProject() {
          if (!this.project) {
            return;
          }
          await this.runAction('扫描项目', async () => {
            this.scan = await window.CodeFixApi.scanProject(this.project.id, this.apiOptions());
            this.currentStage = '已扫描';
          });
        },

        // selectEngineeringError 同步工程诊断选择，并清除上一条错误对应的 AI 复核结果，避免建议错配。
        selectEngineeringError(index) {
          this.selectedErrorIndex = index;
          this.modelResult = null;
        },

        // runDiagnosis 调用完整诊断 API。
        // 它一次性接收构建、错误、上下文、诊断和报告 URL，前端负责把这些证据组织到不同区域展示。
        async runDiagnosis() {
          if (!this.project) {
            return;
          }
          await this.runAction('运行诊断', async () => {
            const result = await window.CodeFixApi.runDiagnosis(this.project.id, this.apiOptions());
            this.progressLog = result.progress || [];
            this.build = result.build;
            this.errors = result.errors || [];
            this.contexts = result.contexts || [];
            this.diagnoses = result.diagnoses || [];
            this.reportUrl = result.report_url || '';
            this.selectedErrorIndex = 0;
            this.currentStage = this.build && this.build.success ? '构建成功' : '诊断完成';
            await this.loadReport();
          });
        },

        // runTestFlow 调用测试生成与执行 API。
        // CMake、CTest 和日志解析不放在浏览器中做，浏览器只展示后端返回的 TestGenerationResult 和 TestRunResult。
        async runTestFlow() {
          if (!this.project) {
            return;
          }
          await this.runAction('生成并运行测试', async () => {
            const result = await window.CodeFixApi.runTestFlow(this.project.id, this.apiOptions());
            this.testGeneration = result.generation;
            this.testRun = result.run;
            this.currentStage = this.testRun && this.testRun.success ? '测试完成' : '测试失败';
          });
        },

        // loadReport 只获取 Markdown 文本；安全渲染仍由展示层的统一入口负责。
        async loadReport() {
          if (!this.project) {
            return;
          }
          const report = await window.CodeFixApi.getReport(this.project.id, this.apiOptions());
          this.reportMarkdown = report;
          if (report) {
            this.currentStage = this.currentStage === '测试完成' ? '测试完成' : '报告完成';
          }
        },

        // analyzeWithModel 自动提交当前工程诊断快照；API 合同仍只有 prompt，结果只停留在非证据复核区。
        async analyzeWithModel() {
          if (!this.modelDiagnosticPrompt) {
            return;
          }
          await this.runAction('请求 AI 诊断复核', async () => {
            this.modelResult = await window.CodeFixApi.analyzeModel(
              this.modelDiagnosticPrompt,
              this.apiOptions()
            );
          });
        },

        // parseAgentContext 将高级上下文限制为 string->string；保留调度键不能从浏览器注入。
        parseAgentContext() {
          const raw = this.agentForm.contextText.trim();
          if (!raw) {
            return {};
          }
          const value = JSON.parse(raw);
          if (!value || Array.isArray(value) || typeof value !== 'object') {
            throw new Error('调查补充信息必须是 JSON 对象。');
          }
          const entries = Object.entries(value);
          if (entries.some(([key, item]) => key === 'codefix_agent_runtime' || typeof item !== 'string')) {
            throw new Error('调查补充信息只允许字符串键值，且不能包含内部保留字段。');
          }
          return Object.fromEntries(entries);
        },

        async loadAgentSkills() {
          try {
            const response = await window.CodeFixApi.getAgentSkills(this.apiOptions());
            this.agentSkills = response.items || [];
          } catch (error) {
            // 首屏仍允许使用旧 CodeBuild 工作台；Agent 区域会在用户操作时显示完整错误。
            this.agentSkills = [];
          }
        },

        // prepareNewAgentTaskId 为新的调查生成浏览器侧标识，避免把内部任务 ID 变成默认必填项。
        // API 合同仍要求 task_id，因此这个转换属于交互层，而不是后端路由或证据层。
        prepareNewAgentTaskId() {
          if (this.agentTask || !/^[A-Za-z0-9_-]+$/.test(this.agentForm.taskId)) {
            this.agentForm.taskId = `agent-ui-${Date.now()}`;
          }
          return this.agentForm.taskId;
        },

        // onDemoFileSelected 在浏览器内验证用户选择的公开演示输入；
        // 它只准备普通 goal/context，不创建任务，也不解释或生成诊断答案。
        async onDemoFileSelected(event) {
          const selectionVersion = ++this.demoFileSelectionVersion;
          const input = event?.target;
          const file = input?.files?.[0];
          this.demoPackage = null;
          this.demoFileName = file?.name || '';
          this.demoFileError = '';
          this.agentForm.goal = '';
          this.agentForm.contextText = '{}';
          if (!file) {
            return;
          }
          try {
            if (!Number.isInteger(file.size) || file.size <= 0 || file.size > 64 * 1024) {
              throw new Error('演示文件必须大于 0 且不超过 64 KiB。');
            }
            let source = '';
            try {
              source = new TextDecoder('utf-8', { fatal: true }).decode(
                await file.arrayBuffer()
              );
            } catch {
              throw new Error('演示文件不是有效的 UTF-8 文本。');
            }
            // 旧读取（包括错误）不能覆盖后来选择或重置后的输入。
            if (selectionVersion !== this.demoFileSelectionVersion) return;
            const value = JSON.parse(source);
            this.demoPackage = validateDemoPackage(value, file.name, file.size);
            this.agentForm.goal = this.demoPackage.incident.goal;
            this.agentForm.contextText = JSON.stringify(
              this.demoPackage.incident.context, null, 2
            );
          } catch (error) {
            if (selectionVersion !== this.demoFileSelectionVersion) return;
            this.demoFileError = error instanceof SyntaxError
              ? '演示文件不是有效的 UTF-8 JSON。'
              : (error instanceof Error ? error.message : String(error));
            if (input) {
              input.value = '';
            }
          }
        },

        // submitDemoPackage 通过既有 createAgentTask 提交经过预览的输入；
        // 文件不会选择 Skill、工具或答案，后端仍拥有完整调查决策权。
        async submitDemoPackage() {
          if (!this.demoPackage) {
            this.demoFileError = '请先选择并通过校验的演示文件。';
            return;
          }
          this.agentForm.taskId = `agent-demo-${this.demoPackage.case_id}-${Date.now()}`;
          this.agentForm.goal = this.demoPackage.incident.goal;
          this.agentForm.contextText = JSON.stringify(
            this.demoPackage.incident.context, null, 2
          );
          await this.createAgentTask();
        },

        // createAgentTask 只提交领域无关 goal/context；任务 ID 自动生成，Skill 与 Profile 仍由后端路由。
        async createAgentTask() {
          await this.runAction('创建只读 Agent 调查', async () => {
            const taskId = this.prepareNewAgentTaskId();
            const goal = this.agentForm.goal.trim();
            if (!goal) {
              throw new Error('请先描述需要调查的问题。');
            }
            this.closeAgentStream();
            this.clearAgentResources();
            const response = await window.CodeFixApi.createAgentTask({
              task_id: taskId,
              description: goal,
              context: this.parseAgentContext()
            }, this.apiOptions());
            this.agentTask = response.task;
            this.agentLookupTaskId = taskId;
            await this.refreshAgentResources(taskId);
            if (!this.agentTerminal) {
              this.startAgentStream(taskId);
            }
          });
        },

        async loadAgentTask() {
          const taskId = this.agentLookupTaskId.trim();
          if (!taskId) {
            return;
          }
          if (!/^[A-Za-z0-9_-]+$/.test(taskId)) {
            this.errorMessage = '任务 ID 只能包含字母、数字、下划线和连字符。';
            return;
          }
          await this.runAction('读取已持久化 Agent 调查', async () => {
            this.closeAgentStream();
            this.clearAgentResources();
            await this.refreshAgentResources(taskId);
            this.agentForm.taskId = taskId;
            if (!this.agentTerminal) {
              this.startAgentStream(taskId);
            }
          });
        },

        // refreshAgentResources 重新读取权威资源。404 仅表示异步阶段尚未产出，不会合成占位事实。
        async refreshAgentResources(taskId = this.agentForm.taskId.trim()) {
          if (!taskId) {
            return;
          }
          if (this.agentRefreshing) {
            // 高频 SSE 只合并重复刷新，不能丢掉刷新期间到达的终态通知。
            this.agentRefreshPending = true;
            return;
          }
          this.agentRefreshing = true;
          try {
            this.agentTask = await window.CodeFixApi.getAgentTask(taskId, this.apiOptions());
            const names = ['state', 'plan', 'knowledge', 'tools', 'evidence', 'events', 'report'];
            const results = await Promise.allSettled(names.map((name) =>
              window.CodeFixApi.getAgentResource(taskId, name, this.apiOptions())
            ));
            const value = (index) => results[index].status === 'fulfilled' ? results[index].value : null;
            this.agentState = value(0);
            this.agentPlan = value(1);
            this.agentKnowledge = value(2)?.items || [];
            this.agentTools = value(3)?.items || [];
            this.agentEvidence = value(4)?.items || [];
            this.agentEvents = value(5)?.items || [];
            this.agentReport = value(6);
            if (this.agentReport) {
              this.agentCanonicalReportMarkdown = await window.CodeFixApi.getAgentReportMarkdown(
                taskId, this.apiOptions()
              );
              try {
                this.agentReportMarkdown =
                  await window.CodeFixApi.getAgentLocalizedReportMarkdown(
                    taskId, this.apiOptions()
                  );
                this.agentReportLocalizationStatus = '中文派生报告已通过完整性校验';
              } catch (error) {
                this.agentReportMarkdown = this.agentCanonicalReportMarkdown;
                this.agentReportLocalizationStatus =
                  '中文翻译暂不可用，当前显示 canonical 原文';
              }
            }
            if (this.agentTerminal) {
              this.closeAgentStream();
              this.agentStreamState = '持久化终态';
            }
          } finally {
            this.agentRefreshing = false;
            if (this.agentRefreshPending) {
              this.agentRefreshPending = false;
              await this.refreshAgentResources(taskId);
            }
          }
        },

        // SSE 只作为刷新信号；所有展示字段随后仍从 Repository-backed GET 资源读取。
        startAgentStream(taskId) {
          this.closeAgentStream();
          this.agentStreamState = '实时更新中';
          this.agentStream = window.CodeFixApi.openAgentEventStream(taskId, {
            onUpdate: () => this.refreshAgentResources(taskId),
            onError: () => {
              if (!this.agentTerminal) {
                this.agentStreamState = '连接中断，可手动刷新';
              }
            }
          }, this.apiOptions());
        },

        closeAgentStream() {
          const wasOpen = this.agentStream !== null;
          if (this.agentStream) {
            this.agentStream.close();
            this.agentStream = null;
          }
          if (wasOpen) {
            this.agentStreamState = '已停止';
          }
        },

        clearAgentResources() {
          this.agentTask = null;
          this.agentState = null;
          this.agentPlan = null;
          this.agentKnowledge = [];
          this.agentTools = [];
          this.agentEvidence = [];
          this.agentEvents = [];
          this.agentReport = null;
          this.agentReportMarkdown = '';
          this.agentCanonicalReportMarkdown = '';
          this.agentReportLocalizationStatus = '等待中文报告';
          this.agentRefreshPending = false;
          this.agentStreamState = '未连接';
        },

        // resetWorkbench 把页面恢复到初始状态。
        // 这个动作只清理浏览器状态，不删除后端 workspace，避免前端误操作破坏用户项目。
        resetWorkbench() {
          ++this.demoFileSelectionVersion;
          this.currentStage = '未导入';
          this.loading = false;
          this.activeAction = '';
          this.errorMessage = '';
          this.backendHealth = null;
          this.project = null;
          this.scan = null;
          this.build = null;
          this.errors = [];
          this.selectedErrorIndex = 0;
          this.contexts = [];
          this.diagnoses = [];
          this.progressLog = [];
          this.testGeneration = null;
          this.testRun = null;
          this.reportUrl = '';
          this.reportMarkdown = '';
          this.modelResult = null;
          this.agentForm.taskId = `agent-ui-${Date.now()}`;
          this.agentForm.goal = '';
          this.agentForm.contextText = '{}';
          this.demoPackage = null;
          this.demoFileName = '';
          this.demoFileError = '';
          if (this.$refs.demoFileInput) {
            this.$refs.demoFileInput.value = '';
          }
          this.agentLookupTaskId = '';
          this.closeAgentStream();
          this.clearAgentResources();
        },

        yesNo(value) {
          return value ? '是' : '否';
        },

        shortPath(path) {
          if (!path) {
            return '';
          }
          const normalized = path.replace(/\\/g, '/');
          const parts = normalized.split('/');
          return parts.slice(-2).join('/');
        }
      }
    });
  }

  createWorkbenchApp().mount('#app');
})();
