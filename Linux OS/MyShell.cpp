
#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <fcntl.h>  
#include <cerrno>     
#include <cstdio>    
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

using namespace std;

// Shell运行过程中需要维护的信息
enum class RedirType
{
    None,       // 没有重定向
    Input,      // 输入重定向 <
    Output,     // 覆盖输出重定向 >
    Append      // 追加输出重定向 >>
};
struct ShellContext
{
    int last_status = 0;   // 上一条命令的退出状态
    bool running = true;   // 是否继续运行Shell
};
struct RedirInfo
{
    RedirType type = RedirType::None;

    string filename;
};
struct CommandInfo
{
    // 真正传递给程序的命令参数
    vector<string> args;

    // 这条命令是否需要重定向
    RedirInfo redir;
};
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


vector<string> ParseCommandLine(const string& command);
bool ParseRedirection(const string& command,
    CommandInfo& cmd,
    string& error)
{


    size_t pos = command.find_first_of("<>");

    // 没有重定向
    if (pos == string::npos)
    {
        // 仍然使用你之前完成的解析函数
        cmd.args = ParseCommandLine(command);

        return true;
    }

    size_t op_len = 1;
    if (command[pos] == '<')
    {
        cmd.redir.type = RedirType::Input;
    }
    else if (command[pos] == '>')
    {
        if (command[pos + 1] == '>')
        {
            cmd.redir.type = RedirType::Append;
            op_len++;
        }
        else
        {
            cmd.redir.type = RedirType::Output;
        }
    }

    string command_part = command.substr(0, pos);
    string filename_part;

    size_t left = pos + op_len;
    size_t right = command.size() - 1;
    while (command[right] == ' ')
    {
        right--;
    }
    while (command[left] == ' ')
    {
        left++;
    }
    filename_part = command.substr(left, right - left + 1);
    if (command_part.empty())
    {
        error = "缺少要执行的命令";
        return false;
    }
    if (filename_part.empty())
    {
        error = "缺少重定向文件名";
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

    cmd.args = ParseCommandLine(command_part);
    if (cmd.args.size() < 1)
    {
        return false;
    }

    return true;
}
bool ReadCommandLine(string& command)
{
    return static_cast<bool>(getline(cin, command));
}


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



bool IsBuiltin(const string& command)
{

    return command == "cd" ||
        command == "exit" ||
        command == "export" ||
        command == "echo";


    return false; // TODO：替换为实际判断逻辑
}



int ApplyRedirection(const RedirInfo& redir)
{

    if (redir.type == RedirType::None)
    {
        return 0;
    }

    int fd = -1;
    int target = (redir.type == RedirType::Input)
        ? STDIN_FILENO
        : STDOUT_FILENO;
    if (redir.type == RedirType::Input)
    {
        fd = open(redir.filename.c_str(), O_RDONLY);
        target = dup2(fd, 0);
    }
    if (redir.type == RedirType::Output)
    {
        fd = open(redir.filename.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0664);
        target = dup2(fd, 1);

    }

    if (redir.type == RedirType::Append)
    {
        fd = open(redir.filename.c_str(), O_WRONLY | O_CREAT | O_APPEND, 0664);
        target = dup2(fd, 1);
    }

    if (fd == -1)
    {
        perror("open");
        return -1;
    }
    if (target == -1)
    {
        perror("dup2");
        return -1;
    }

    if (fd != target)
    {
        close(fd);
    }
    return 0;
}
int ExecuteBuiltin(const vector<string>& args,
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
        const char* path = NULL;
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
            fprintf(stderr, "cd:目录不存在\n");
            return 2;
        }
        if (path == NULL)
        {
            cerr << "cd: HOME not set" << endl;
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
                // 输出上一条命令的退出状态
                cout << context.last_status;
            }
            else if (!args[i].empty() && args[i][0] == '$')
            {
                // 去掉$，查询环境变量
                string name = args[i].substr(1);

                const char* value = getenv(name.c_str());

                if (value != nullptr)
                {
                    cout << value;
                }
            }
            else
            {
                // 普通字符串直接输出
                cout << args[i];
            }
        }

        cout << endl;

        return 0;
    }
    return 1; // TODO
}

int ExecuteBuiltinWithRedirection(
    const CommandInfo& cmd,
    ShellContext& context)
{
    // 没有重定向，保持原有行为
    if (cmd.redir.type == RedirType::None)
    {
        return ExecuteBuiltin(cmd.args, context);
    }
    int target = -1;
    if (cmd.redir.type == RedirType::Input)
    {
        target = STDIN_FILENO;
    }
    else
    {
        target = STDOUT_FILENO;
    }

    cout.flush();
    fflush(stdout);
    int saved_fd = dup(target);

    if (saved_fd < 0)
    {
        perror("dup");
        return 1;
    }

    int fd = ApplyRedirection(cmd.redir);
    if (fd < 0)
    {
        perror("ApplyRedirection");
        close(saved_fd);
        return 1;
    }

    int flag = ExecuteBuiltin(cmd.args, context);
    cout.flush();
    cerr.flush();
    fflush(stdout);

    if (dup2(saved_fd, target) < 0)
    {
        perror("restore dup2");
        return -1;
    }
    close(saved_fd);

    return flag;
}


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


int WaitForChild(pid_t pid)
{
    int status = 0;
    pid_t ret = waitpid(pid, &status, 0);
    if (ret == -1)
    {
        perror("waitpid fail");
        return 1;
    }
    if (WIFEXITED(status))
    {
        return WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status))
    {
        int sig = WTERMSIG(status);
        return 128 + sig;
    }

    return 1; // TODO
}


int ExecuteExternal(const CommandInfo& cmd)
{
    vector<char*> argv = BuildArgv(cmd.args);


    cout.flush();
    cerr.flush();

    pid_t pid = fork();

    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {

        if (ApplyRedirection(cmd.redir) < 0)
        {
            perror("redirection");
            _exit(1);
        }

        execvp(argv[0], argv.data());

        int err = errno;

        perror("execvp");

        _exit(
            (err == ENOENT || err == ENOTDIR)
            ? 127
            : 126
        );
    }

    return WaitForChild(pid);
}


void RunShell()
{
    ShellContext context;

    while (context.running)
    {
        PrintPrompt();

        string command;

        if (!ReadCommandLine(command))
        {
            cout << endl;
            break;
        }
        CommandInfo cmd;

        string error;
        if (!ParseRedirection(command, cmd, error))
        {
            cerr << "myshell: " << error << endl;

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
            context.last_status =
                ExecuteExternal(cmd);
        }
    }
}

// ====================================================
// 10. 程序入口
// ====================================================

int main()
{
    RunShell();

    return 0;
}
