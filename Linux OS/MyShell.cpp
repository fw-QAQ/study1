

#define _POSIX_C_SOURCE 200809L

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <fcntl.h>
#include <cerrno>
#include <cstdio>
#include <csignal>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

using namespace std;

/*
 * MyShell 综合实验：
 * 1. 内建命令 cd / exit / export / echo
 * 2. 单命令输入、输出及追加重定向
 * 3. 双外部命令匿名管道：cmd1 | cmd2
 * 4. SIGINT：Shell 忽略 Ctrl+C，
 *    执行外部命令的子进程恢复默认行为
 *
 * 限制：不支持引号、转义、多级管道、
 * 后台作业和完整作业控制。
 */

 // RedirType：定义文件重定向类型。
enum class RedirType
{
    None,
    Input,
    Output,
    Append
};

// ShellContext：保存Shell运行状态和上一条命令的退出状态。
struct ShellContext
{
    int last_status = 0;
    bool running = true;
};

// RedirInfo：记录重定向类型和目标文件名。
struct RedirInfo
{
    RedirType type = RedirType::None;
    string filename;
};

// CommandInfo：保存命令参数和重定向配置。
struct CommandInfo
{
    vector<string> args;
    RedirInfo redir;
};

vector<string> ParseCommandLine(const string& command);

/*
 * PrintPrompt：打印当前工作目录作为命令提示符。
 */
void PrintPrompt()
{
    char path[1024];

    if (getcwd(path, sizeof(path)) != nullptr)
    {
        cout << "[" << path << "]$ " << flush;
    }
    else
    {
        cout << "myshell$ " << flush;
    }
}

/*
 * ParseRedirection：解析一条命令的 <、>、>>。
 * 返回true表示成功，失败时通过error返回具体原因。
 * 一条命令最多允许一个重定向操作。
 */
bool ParseRedirection(
    const string& command,
    CommandInfo& cmd,
    string& error)
{
    size_t pos = command.find_first_of("<>");

    if (pos == string::npos)
    {
        cmd.args = ParseCommandLine(command);
        return true;
    }

    size_t op_len = 1;

    if (command[pos] == '<')
    {
        cmd.redir.type = RedirType::Input;
    }
    else if (pos + 1 < command.size()
        && command[pos + 1] == '>')
    {
        cmd.redir.type = RedirType::Append;
        op_len = 2;
    }
    else
    {
        cmd.redir.type = RedirType::Output;
    }

    string command_part = command.substr(0, pos);
    string filename_part = command.substr(pos + op_len);

    cmd.args = ParseCommandLine(command_part);

    if (cmd.args.empty())
    {
        error = "缺少要执行的命令";
        return false;
    }

    if (filename_part.find_first_of("<>") != string::npos)
    {
        error = "暂不支持多个重定向";
        return false;
    }

    vector<string> files = ParseCommandLine(filename_part);

    if (files.size() != 1)
    {
        error = "重定向后必须且只能有一个文件名";
        return false;
    }

    cmd.redir.filename = files[0];
    return true;
}

/*
 * ReadCommandLine：从标准输入读取用户输入的一整行命令。
 */
bool ReadCommandLine(string& command)
{
    return static_cast<bool>(getline(cin, command));
}

/*
 * ParseCommandLine：按空白拆分命令行。
 * 不处理引号、转义和变量展开。
 */
vector<string> ParseCommandLine(const string& command)
{
    vector<string> args;
    istringstream iss(command);
    string arg;

    while (iss >> arg)
    {
        args.push_back(arg);
    }

    return args;
}

/*
 * IsBuiltin：判断命令是否由Shell自行执行。
 */
bool IsBuiltin(const string& command)
{
    return command == "cd" ||
        command == "exit" ||
        command == "export" ||
        command == "echo";
}

/*
 * ApplyRedirection：
 * 使用open()打开目标文件，
 * 再使用dup2()替换标准输入或标准输出。
 *
 * 返回：0成功，-1失败。
 * 修改的是当前进程的文件描述符表。
 */
int ApplyRedirection(const RedirInfo& redir)
{
    if (redir.type == RedirType::None)
    {
        return 0;
    }

    int target = redir.type == RedirType::Input
        ? STDIN_FILENO
        : STDOUT_FILENO;

    int fd = -1;

    if (redir.type == RedirType::Input)
    {
        fd = open(redir.filename.c_str(), O_RDONLY);
    }
    else if (redir.type == RedirType::Output)
    {
        fd = open(
            redir.filename.c_str(),
            O_WRONLY | O_CREAT | O_TRUNC,
            0664);
    }
    else if (redir.type == RedirType::Append)
    {
        fd = open(
            redir.filename.c_str(),
            O_WRONLY | O_CREAT | O_APPEND,
            0664);
    }

    if (fd < 0)
    {
        perror("open");
        return -1;
    }

    if (dup2(fd, target) < 0)
    {
        perror("dup2");
        close(fd);
        return -1;
    }

    if (fd != target)
    {
        close(fd);
    }

    return 0;
}

/*
 * ExecuteBuiltin：在Shell当前进程中执行内建命令。
 *
 * cd：修改工作目录。
 * export：修改环境变量。
 * echo：输出参数、环境变量或上一条命令状态。
 * exit：退出Shell。
 *
 * 返回命令退出状态。
 */
int ExecuteBuiltin(
    const vector<string>& args,
    ShellContext& context)
{
    if (args[0] == "exit")
    {
        if (args.size() != 1)
        {
            fprintf(stderr, "用户退出\n");
            return 2;
        }

        context.running = false;
        exit(context.last_status);
    }

    if (args[0] == "cd")
    {
        const char* path = nullptr;

        if (args.size() == 1)
        {
            path = getenv("HOME");
        }
        else if (args.size() == 2)
        {
            path = args[1].c_str();
        }
        else
        {
            fprintf(stderr, "cd: 参数过多\n");
            return 2;
        }

        if (path == nullptr)
        {
            std::cerr << "cd: HOME not set" << endl;
            return 1;
        }

        if (chdir(path) < 0)
        {
            perror("cd");
            return 1;
        }

        return 0;
    }

    if (args[0] == "export")
    {
        if (args.size() != 2)
        {
            fprintf(stderr, "usage: export NAME=VALUE\n");
            return 2;
        }

        string assignment = args[1];
        size_t pos = assignment.find('=');

        if (pos == string::npos || pos == 0)
        {
            fprintf(stderr, "export: invalid assignment\n");
            return 2;
        }

        string name = assignment.substr(0, pos);
        string value = assignment.substr(pos + 1);

        if (setenv(name.c_str(), value.c_str(), 1) < 0)
        {
            perror("export");
            return 1;
        }

        return 0;
    }

    if (args[0] == "echo")
    {
        for (size_t i = 1; i < args.size(); ++i)
        {
            if (i > 1)
            {
                cout << " ";
            }

            if (args[i] == "$?")
            {
                cout << context.last_status;
            }
            else if (!args[i].empty() && args[i][0] == '$')
            {
                string name = args[i].substr(1);
                const char* value = getenv(name.c_str());

                if (value != nullptr)
                {
                    cout << value;
                }
            }
            else
            {
                cout << args[i];
            }
        }

        cout << endl;
        return 0;
    }

    return 1;
}

/*
 * ExecuteBuiltinWithRedirection：
 * 保存Shell原来的标准文件描述符，
 * 执行带重定向的内建命令，
 * 最后恢复标准文件描述符。
 *
 * 避免影响后续Shell提示符和命令执行。
 */
int ExecuteBuiltinWithRedirection(
    const CommandInfo& cmd,
    ShellContext& context)
{
    if (cmd.redir.type == RedirType::None)
    {
        return ExecuteBuiltin(cmd.args, context);
    }

    int target = cmd.redir.type == RedirType::Input
        ? STDIN_FILENO
        : STDOUT_FILENO;

    cout.flush();
    fflush(stdout);

    int saved_fd = dup(target);

    if (saved_fd < 0)
    {
        perror("dup");
        return 1;
    }

    if (ApplyRedirection(cmd.redir) < 0)
    {
        close(saved_fd);
        return 1;
    }

    int flag = ExecuteBuiltin(cmd.args, context);

    cout.flush();
    std::cerr.flush();
    fflush(stdout);

    if (dup2(saved_fd, target) < 0)
    {
        perror("restore dup2");
        close(saved_fd);
        return 1;
    }

    close(saved_fd);

    return flag;
}

/*
 * BuildArgv：
 * 将vector<string>转换为execvp()需要的char*数组。
 * 数组末尾添加nullptr。
 */
vector<char*> BuildArgv(const vector<string>& args)
{
    vector<char*> argv;

    for (const string& a : args)
    {
        argv.push_back(const_cast<char*>(a.c_str()));
    }

    argv.push_back(nullptr);

    return argv;
}

/*
 * WaitForChild：
 * 等待指定PID的子进程退出。
 *
 * 遇到EINTR时重新等待。
 * 正常退出：返回退出码。
 * 信号终止：返回128+信号编号。
 */
int WaitForChild(pid_t pid)
{
    int status = 0;
    pid_t ret;

    do
    {
        ret = waitpid(pid, &status, 0);
    } while (ret < 0 && errno == EINTR);

    if (ret < 0)
    {
        perror("waitpid");
        return 1;
    }

    if (WIFEXITED(status))
    {
        return WEXITSTATUS(status);
    }

    if (WIFSIGNALED(status))
    {
        return 128 + WTERMSIG(status);
    }

    return 1;
}

/*
 * InstallShellSignalPolicy：
 * 设置Shell父进程忽略SIGINT。
 *
 * 目的：避免Ctrl+C直接终止Shell。
 * 成功返回true，否则返回false。
 */
bool InstallShellSignalPolicy()
{
    struct sigaction act = {};

    act.sa_flags = 0;

    if (sigemptyset(&act.sa_mask) < 0)
    {
        perror("sigemptyset");
        return false;
    }

    act.sa_handler = SIG_IGN;

    if (sigaction(SIGINT, &act, nullptr) < 0)
    {
        perror("sigaction(SIGINT, SIG_IGN)");
        return false;
    }

    return true;
}

/*
 * RestoreChildSignalPolicy：
 * fork之后，在外部命令子进程中恢复SIGINT默认处理。
 *
 * 目的：使Ctrl+C能够中断前台命令。
 * 必须在execvp()之前调用。
 */
bool RestoreChildSignalPolicy()
{
    struct sigaction act = {};

    act.sa_flags = 0;

    if (sigemptyset(&act.sa_mask) < 0)
    {
        perror("sigemptyset");
        return false;
    }

    act.sa_handler = SIG_DFL;

    if (sigaction(SIGINT, &act, nullptr) < 0)
    {
        perror("sigaction(SIGINT, SIG_DFL)");
        return false;
    }

    return true;
}

/*
 * ParsePipeline：
 * 将"命令1 | 命令2"拆分成两个CommandInfo。
 *
 * 仅支持一个管道符。
 * 两侧均必须为外部命令。
 * 左侧允许输入重定向 <。
 * 右侧允许输出重定向 > 或 >>。
 */
bool ParsePipeline(
    const string& command,
    CommandInfo& left,
    CommandInfo& right,
    string& error)
{
    size_t pos = command.find('|');

    if (pos == string::npos)
    {
        error = "没有管道";
        return false;
    }

    // 暂不支持多个管道符。
    if (command.find('|', pos + 1) != string::npos)
    {
        error = "暂时不支持多级管道";
        return false;
    }

    string tmp_left = command.substr(0, pos);
    string tmp_right = command.substr(pos + 1);

    if (!ParseRedirection(tmp_left, left, error))
    {
        return false;
    }

    if (!ParseRedirection(tmp_right, right, error))
    {
        return false;
    }

    // 先检查args是否为空，才能访问args[0]。
    if (left.args.empty())
    {
        error = "左侧没有命令";
        return false;
    }

    if (right.args.empty())
    {
        error = "右侧没有命令";
        return false;
    }

    if (left.redir.type != RedirType::None &&
        left.redir.type != RedirType::Input)
    {
        error = "左侧管道只支持输入重定向";
        return false;
    }

    if (right.redir.type == RedirType::Input)
    {
        error = "右侧管道不支持输入重定向";
        return false;
    }

    if (IsBuiltin(left.args[0]) || IsBuiltin(right.args[0]))
    {
        error = "当前管道不支持内建命令";
        return false;
    }

    return true;
}

/*
 * ExecutePipeline：
 * 创建一个匿名管道和两个子进程。
 *
 * 左侧进程：标准输出连接到管道写端。
 * 右侧进程：标准输入连接到管道读端。
 *
 * Shell父进程关闭管道两端，
 * 等待两个子进程结束，
 * 返回右侧命令的退出状态。
 */
int ExecutePipeline(
    const CommandInfo& left,
    const CommandInfo& right)
{
    int fds[2];

    if (pipe(fds) < 0)
    {
        perror("pipe");
        return 1;
    }

    cout.flush();
    std::cerr.flush();
    fflush(stdout);


    pid_t left_pid = fork();

    if (left_pid < 0)
    {

        perror("fork left");

        close(fds[0]);
        close(fds[1]);

        return 1;
    }

    if (left_pid == 0)
    {
        // 左子进程：恢复SIGINT默认处理。
        if (!RestoreChildSignalPolicy())
        {
            _exit(1);
        }

        // 将标准输出重定向到管道写端。
        if (dup2(fds[1], STDOUT_FILENO) < 0)
        {
            perror("dup2 left");
            _exit(1);
        }

        // 复制完成后关闭原来的管道描述符。
        close(fds[0]);
        close(fds[1]);

        // 左侧允许输入重定向。
        if (ApplyRedirection(left.redir) < 0)
        {
            _exit(1);
        }

        vector<char*> argv = BuildArgv(left.args);

        execvp(argv[0], argv.data());

        // execvp()只有执行失败才会返回。
        int err = errno;
        perror("execvp left");

        _exit(
            (err == ENOENT || err == ENOTDIR)
            ? 127
            : 126);
    }

    // ========== 创建右侧子进程 ==========

    pid_t right_pid = fork();

    if (right_pid < 0)
    {
        // 右子进程创建失败，
        // 但左子进程已经创建成功。
        perror("fork right");

        // 父进程关闭管道两端。
        close(fds[0]);
        close(fds[1]);

        // 终止并回收已经创建的左子进程。
        // 仅用于第二次fork失败的异常清理。
        if (kill(left_pid, SIGKILL) < 0 && errno != ESRCH)
        {
            perror("kill left child");
        }

        WaitForChild(left_pid);

        // 返回失败状态，让Shell继续接收命令。
        return 1;
    }

    if (right_pid == 0)
    {
        // 右子进程：恢复SIGINT默认处理。
        if (!RestoreChildSignalPolicy())
        {
            _exit(1);
        }

        // 将标准输入重定向到管道读端。
        if (dup2(fds[0], STDIN_FILENO) < 0)
        {
            perror("dup2 right");
            _exit(1);
        }

        // 复制完成后关闭原来的管道描述符。
        close(fds[0]);
        close(fds[1]);

        // 右侧允许输出或追加重定向。
        if (ApplyRedirection(right.redir) < 0)
        {
            _exit(1);
        }

        vector<char*> argv = BuildArgv(right.args);

        execvp(argv[0], argv.data());

        int err = errno;
        perror("execvp right");

        _exit(
            (err == ENOENT || err == ENOTDIR)
            ? 127
            : 126);
    }

    // ========== Shell父进程 ==========

    // 父进程不负责读写管道，必须关闭两端。
    // 这也能保证读端在所有写端关闭后观察到EOF。
    close(fds[0]);
    close(fds[1]);

    // 两个子进程都需要回收。
    // 本实验返回右侧命令的退出状态。
    WaitForChild(left_pid);

    return WaitForChild(right_pid);
}

/*
 * ExecuteExternal：
 * fork创建子进程执行普通外部命令。
 *
 * 子进程：
 * 1. 恢复SIGINT默认行为。
 * 2. 处理文件重定向。
 * 3. execvp()执行目标程序。
 *
 * 父进程：
 * waitpid()等待子进程并返回状态。
 */
int ExecuteExternal(const CommandInfo& cmd)
{
    vector<char*> argv = BuildArgv(cmd.args);

    cout.flush();
    std::cerr.flush();

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {
        if (!RestoreChildSignalPolicy())
        {
            _exit(1);
        }

        if (ApplyRedirection(cmd.redir) < 0)
        {
            _exit(1);
        }

        execvp(argv[0], argv.data());

        int err = errno;
        perror("execvp");

        _exit(
            (err == ENOENT || err == ENOTDIR)
            ? 127
            : 126);
    }

    return WaitForChild(pid);
}

/*
 * RunShell：
 * Shell主循环。
 *
 * 1. 安装Shell的SIGINT处理策略。
 * 2. 显示命令提示符。
 * 3. 读取用户命令。
 * 4. 优先识别管道。
 * 5. 解析重定向、内建或外部命令。
 * 6. 更新上一条命令的退出状态。
 */
void RunShell()
{
    ShellContext context;

    if (!InstallShellSignalPolicy())
    {
        return;
    }

    while (context.running)
    {
        PrintPrompt();

        string command;

        if (!ReadCommandLine(command))
        {
            cout << endl;
            break;
        }

        // ========== 管道命令 ==========

        if (command.find('|') != string::npos)
        {
            CommandInfo left;
            CommandInfo right;
            string error;

            if (!ParsePipeline(command, left, right, error))
            {
                std::cerr << "myshell: " << error << endl;
                context.last_status = 2;
                continue;
            }

            context.last_status =
                ExecutePipeline(left, right);

            continue;
        }

        // ========== 普通命令 ==========

        CommandInfo cmd;
        string error;

        if (!ParseRedirection(command, cmd, error))
        {
            std::cerr << "myshell: " << error << endl;
            context.last_status = 2;
            continue;
        }

        if (cmd.args.empty())
        {
            continue;
        }

        if (IsBuiltin(cmd.args[0]))
        {
            context.last_status =
                ExecuteBuiltinWithRedirection(cmd, context);
        }
        else
        {
            context.last_status = ExecuteExternal(cmd);
        }
    }
}

// main：程序入口，启动交互式Shell。
int main()
{
    RunShell();
    return 0;
}