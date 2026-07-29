(function () {
  const DEFAULT_API_BASE = 'http://127.0.0.1:8765/api';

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

  // getReport 获取 Markdown 报告文本。
  // 第一版报告区用纯文本预览，后续要接 markdown-it 或下载接口时，只改这里即可。
  async function getReport(projectId, options = 'mock') {
    const config = normalizeOptions(options);
    if (config.mode === 'mock') {
      await delay(180);
      return window.CodeFixMock.reportMarkdown;
    }

    return requestText(`/projects/${projectId}/report/markdown`, config);
  }

  window.CodeFixApi = {
    checkHealth,
    importProject,
    scanProject,
    runDiagnosis,
    runTestFlow,
    getReport
  };
})();
