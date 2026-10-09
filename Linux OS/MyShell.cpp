#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <cstring>
#include <cstdlib>

#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>

using namespace std;

// Shell运行过程中需要维护的信息

struct ShellContext
{
    int last_status = 0;   // 上一条命令的退出状态
    bool running = true;   // 是否继续运行Shell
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

// ====================================================
// 2. 获取用户输入
// ====================================================

bool ReadCommandLine(string& command)
{
    return static_cast<bool>(getline(cin, command));
}

// ====================================================
// 3. 解析命令
// ====================================================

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

// ====================================================
// 4. 判断是否为内建命令
// ====================================================

bool IsBuiltin(const string& command)
{
    return command == "cd" ||
        command == "exit" ||
        command == "export" ||
        command == "echo";


    return false; // TODO：替换为实际判断逻辑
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

// ====================================================
// 6. 将vector<string>转换为execvp需要的argv
// ====================================================

vector<char*> BuildArgv(const vector<string>& args)
{

    vector<char*> argv;

    (void)args;

    // TODO：将args中的参数加入argv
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


int ExecuteExternal(const vector<string>& args)
{
    vector<char*> argv = BuildArgv(args);
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork fail");
        return  -1;
    }
    else if (pid == 0)
    {
        execvp(argv[0], argv.data());
        int err = errno;
        perror("execvp");
        _exit(err == ENOENT ? 127 : 126);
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

        vector<string> args = ParseCommandLine(command);

        if (args.empty())
        {
            continue;
        }

        if (IsBuiltin(args[0]))
        {
            context.last_status =
                ExecuteBuiltin(args, context);
        }
        else
        {
            context.last_status =
                ExecuteExternal(args);
        }
    }
}
int main()
{
    RunShell();
    return 0;
}

