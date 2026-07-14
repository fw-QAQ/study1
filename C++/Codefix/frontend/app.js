(function () {
  const { createApp } = Vue;

  // createWorkbenchApp 创建 CodeFix-Agent 的轻量 Vue 工作台。
  // 第一版把状态和事件集中在一个入口里，是为了让学习者先看清楚“页面状态 -> 用户动作 -> API 边界 -> 展示结果”的完整链路。
  function createWorkbenchApp() {
    return createApp({
      data() {
        return {
          backendMode: 'mock',
          apiBase: 'http://127.0.0.1:8765/api',
          currentStage: '未导入',
          loading: false,
          activeAction: '',
          errorMessage: '',
          backendHealth: null,
          projectForm: {
            name: 'sample_project',
            sourcePath: '/home/zhilin/projects/codefix-agent/sample_project'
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
          reportPath: '',
          reportMarkdown: ''
        };
      },

      computed: {
        selectedContext() {
          return this.contexts[this.selectedErrorIndex] || null;
        },

        selectedDiagnosis() {
          return this.diagnoses[this.selectedErrorIndex] || null;
        },

        generatedFunctions() {
          return this.testGeneration ? this.testGeneration.generated_functions : [];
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

        // evidenceItems 汇总当前演示链路已经产生的关键证据。
        // 把日志、报告和测试产物集中成统一列表，是为了让演示时不用在多个区域来回寻找文件路径。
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

          if (this.reportPath) {
            items.push({
              stage: '报告',
              name: 'diagnosis.md',
              status: this.reportMarkdown ? '已读取' : '已生成',
              tone: 'good',
              value: this.reportPath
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

      methods: {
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
            this.reportPath = '';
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

        // runDiagnosis 调用完整诊断 API。
        // 它一次性接收构建、错误、上下文、诊断和报告路径，前端负责把这些证据组织到不同区域展示。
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
            this.reportPath = result.report_path || '';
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

        // loadReport 只获取 Markdown 文本并放到报告区。
        // 第一版不做 Markdown 渲染库，先保证诊断报告能够通过前端被用户看到。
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

        // resetWorkbench 把页面恢复到初始状态。
        // 这个动作只清理浏览器状态，不删除后端 workspace，避免前端误操作破坏用户项目。
        resetWorkbench() {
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
          this.reportPath = '';
          this.reportMarkdown = '';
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
