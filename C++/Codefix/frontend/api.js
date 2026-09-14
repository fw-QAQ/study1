(function () {
  const DEFAULT_API_BASE = window.location.protocol === 'http:' || window.location.protocol === 'https:'
    ? `${window.location.origin}/api`
    : 'http://127.0.0.1:8765/api';

  // delay 用来模拟后端任务耗时。
  // 轻量前端先跑 mock 流程，通过短暂停顿让 loading、状态切换和按钮禁用都能被验证。
  function delay(ms) {
    return new Promise((resolve) => setTimeout(resolve, ms));
  }

  // normalizeOptions 兼容旧的字符串模式和新的对象配置。
  // 这样上一阶段写好的调用方式不会被硬切断，同时新阶段可以显式传入 API 地址，保持阶段之间的演进平滑。
  function normalizeOptions(options = 'mock') {
    if (typeof options === 'string') {
      return {
        mode: options,
        apiBase: DEFAULT_API_BASE
      };
    }

    const mode = options && options.mode ? options.mode : 'mock';
    const rawApiBase = options && options.apiBase ? options.apiBase : DEFAULT_API_BASE;
    return {
      mode,
      apiBase: rawApiBase.replace(/\/+$/, '')
    };
  }

  // apiUrl 统一拼接后端地址。
  // 前端表单只保存 base url，具体资源路径仍由 API 层管理，避免页面模板里散落接口路径。
  function apiUrl(apiBase, path) {
    return `${apiBase}${path.startsWith('/') ? path : `/${path}`}`;
  }

  // requestJson 是未来接真实后端时的统一 JSON 请求入口。
  // 页面只调用 CodeFixApi，不直接写 fetch，这样后端从 mock 切到 HTTP API 时不用改 UI 逻辑。
  async function requestJson(path, requestOptions = {}, apiOptions = {}) {
    const config = normalizeOptions(apiOptions);
    const response = await fetch(apiUrl(config.apiBase, path), {
      headers: {
        'Content-Type': 'application/json',
        ...(requestOptions.headers || {})
      },
      ...requestOptions
    });

    if (!response.ok) {
      const errorText = await response.text().catch(() => '');
      throw new Error(`HTTP ${response.status}: ${errorText || response.statusText}`);
    }
    return response.json();
  }

  // requestText 专门处理 Markdown 报告这类纯文本响应。
  // 把文本接口也收进 API 层，可以保持页面只关心“拿到报告内容”，不关心 fetch 的细节。
  async function requestText(path, apiOptions = {}) {
    const config = normalizeOptions(apiOptions);
    const response = await fetch(apiUrl(config.apiBase, path));
    if (!response.ok) {
      const errorText = await response.text().catch(() => '');
      throw new Error(`HTTP ${response.status}: ${errorText || response.statusText}`);
    }
    return response.text();
  }

  // checkHealth 读取开发 API bridge 的后端状态。
  // 连接检查也放在 API 层，是为了让页面只关心“后端是否可用”，不直接绑定具体 health 路径或响应格式。
  async function checkHealth(options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(160);
      return {
        status: 'ok',
        service: 'codefix_mock_api',
        codefix_bin_exists: true,
        codefix_bin: 'mock://build/codefix_mvp',
        workspace_root: 'mock://workspace/projects'
      };
    }

    return requestJson('/health', {
      method: 'GET'
    }, config);
  }

  // importProject 负责把“用户输入的项目”交给后端创建项目记录。
  // 当前 mock 模式只返回固定项目；真实模式会调用导入接口，后端再决定是上传 zip 还是导入服务器路径。
  async function importProject(payload, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(250);
      return {
        ...window.CodeFixMock.project,
        name: payload.name || window.CodeFixMock.project.name,
        sourcePath: payload.sourcePath || window.CodeFixMock.project.sourcePath
      };
    }

    return requestJson('/projects/import', {
      method: 'POST',
      body: JSON.stringify(payload)
    }, config);
  }

  // scanProject 只暴露扫描动作，不让页面知道扫描底层是 ProjectScanner 还是 CLI。
  // 这样未来后端从 codefix_mvp scan 切换为 HTTP service 时，前端仍然调用同一个函数。
  async function scanProject(projectId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(300);
      return window.CodeFixMock.scan;
    }

    return requestJson(`/projects/${projectId}/scan`, {
      method: 'POST'
    }, config);
  }

  // runDiagnosis 对应完整诊断闭环。
  // 它返回构建结果、错误、上下文、诊断和报告 URL，页面只负责展示这些结构化证据。
  async function runDiagnosis(projectId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(500);
      return window.CodeFixMock.diagnosisRun;
    }

    return requestJson(`/projects/${projectId}/diagnose`, {
      method: 'POST'
    }, config);
  }

  // runTestFlow 对应第十阶段的 TestGenerator + TestRunner。
  // 前端只触发“生成并运行测试”，具体 CMake/CTest 命令始终留在后端执行。
  async function runTestFlow(projectId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(450);
      return window.CodeFixMock.testFlow;
    }

    return requestJson(`/projects/${projectId}/tests/flow`, {
      method: 'POST'
    }, config);
  }

  // getReport 获取 Markdown 报告原文；解析与安全展示属于 UI 层，API 边界始终保留文本合同。
  async function getReport(projectId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(180);
      return window.CodeFixMock.reportMarkdown;
    }

    return requestText(`/projects/${projectId}/report/markdown`, config);
  }

  // analyzeModel 只调用受限模型网关；返回内容是辅助建议，不写入诊断证据或报告事实。
  async function analyzeModel(prompt, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(320);
      return {
        status: 'ok',
        classification: 'advisory_non_evidence',
        provider: 'mock',
        model: 'mock-model',
        analysis: [
          '## 最可能根因',
          '当前错误最可能由错误行末尾缺少分号引起。',
          '## 判断依据',
          '编译器在 `return` 前报告语法不完整，且源码上下文中的上一条输出语句没有分号。',
          '## 因果解释',
          '上一条语句未结束，解析器继续读取 `return`，因此在该位置暴露错误。',
          '## 其他可能性',
          '仍应检查错误位置之前是否存在未闭合的括号或宏展开异常。',
          '## 建议操作',
          '人工确认错误行并补充分号，然后重新构建和运行测试。'
        ].join('\n\n')
      };
    }

    return requestJson('/model/analyze', {
      method: 'POST',
      body: JSON.stringify({ prompt })
    }, config);
  }

  // Agent API 始终返回持久化资源；页面不解析服务日志，也不自行判断 Redis/C++ 领域。
  async function getAgentSkills(options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(80);
      return { items: window.CodeFixMock.agent.skills };
    }
    return requestJson('/agent/skills', { method: 'GET' }, config);
  }

  async function createAgentTask(payload, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(120);
      window.CodeFixMock.agent.task.task_id = payload.task_id;
      window.CodeFixMock.agent.task.input_text = payload.description;
      window.CodeFixMock.agent.state.task_id = payload.task_id;
      window.CodeFixMock.agent.state.goal = payload.description;
      return {
        task: window.CodeFixMock.agent.task,
        links: { task: `/api/agent/tasks/${payload.task_id}` }
      };
    }
    return requestJson('/agent/tasks', {
      method: 'POST',
      body: JSON.stringify(payload)
    }, config);
  }

  async function getAgentTask(taskId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(60);
      return window.CodeFixMock.agent.task;
    }
    return requestJson(`/agent/tasks/${encodeURIComponent(taskId)}`, { method: 'GET' }, config);
  }

  async function getAgentResource(taskId, resource, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(40);
      return window.CodeFixMock.agent[resource];
    }
    return requestJson(
      `/agent/tasks/${encodeURIComponent(taskId)}/${resource}`,
      { method: 'GET' },
      config
    );
  }

  async function getAgentReportMarkdown(taskId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(40);
      return window.CodeFixMock.agent.reportMarkdown;
    }
    return requestText(
      `/agent/tasks/${encodeURIComponent(taskId)}/report/markdown`,
      config
    );
  }

  // getAgentLocalizedReportMarkdown 读取后端已做摘要绑定和不可变事实校验的中文派生报告。
  // 使用独立路径可避免翻译失败时把 canonical 原文误标成中文模型报告。
  async function getAgentLocalizedReportMarkdown(taskId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(40);
      return window.CodeFixMock.agent.localizedReportMarkdown ||
        window.CodeFixMock.agent.reportMarkdown;
    }
    return requestText(
      `/agent/tasks/${encodeURIComponent(taskId)}/report/markdown/zh-CN`,
      config
    );
  }

  // SSE 只负责通知页面重新读取权威资源；事件 message 不会被解释成证据或 Verifier 结论。
  function openAgentEventStream(taskId, handlers, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      const timer = window.setTimeout(() => handlers.onUpdate(), 80);
      return { close: () => window.clearTimeout(timer) };
    }
    const source = new EventSource(apiUrl(
      config.apiBase,
      `/agent/tasks/${encodeURIComponent(taskId)}/events/stream`
    ));
    source.onmessage = handlers.onUpdate;
    source.onerror = handlers.onError;
    const eventTypes = [
      'task.created', 'task.status.changed', 'skill.routed', 'tool.completed',
      'evidence.added', 'hypothesis.updated', 'report.ready', 'task.failed',
      'agent.state.created', 'agent.planning', 'agent.action.proposed',
      'agent.plan.revised', 'agent.tool.running', 'agent.observation.recorded',
      'agent.verifier.running', 'agent.completed', 'agent.stopped', 'agent.failed'
    ];
    eventTypes.forEach((eventType) => source.addEventListener(eventType, handlers.onUpdate));
    return source;
  }

  window.CodeFixApi = {
    checkHealth,
    importProject,
    scanProject,
    runDiagnosis,
    runTestFlow,
    getReport,
    analyzeModel,
    getAgentSkills,
    createAgentTask,
    getAgentTask,
    getAgentResource,
    getAgentReportMarkdown,
    getAgentLocalizedReportMarkdown,
    openAgentEventStream
  };
})();
