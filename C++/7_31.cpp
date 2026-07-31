#include<iostream>
#include <optional>
#include <stdexcept>
#include <string>
using namespace std;
// is_safe_project_id 使用字符白名单检查项目 ID。
// 只接受可作为单个目录名的字符，避免路径分隔符和 '..' 改变目录层级。
bool is_safe_project_id(const std::string& project_id) {
    if (project_id.empty()) {
        return false;
    }

    for (const unsigned char ch : project_id) {
        if (!std::isalnum(ch) && ch != '-' && ch != '_') {
            return false;
        }
    }

    return true;
}
enum class TaskStatus {
    Created,
    Running,
    Success,
    Failed,
    Cancelled
};

std::string task_status_to_string(
    TaskStatus status) {
    switch (status) {
    case TaskStatus::Created:
        return "Created";

    case TaskStatus::Running:
        return "Running";

    case TaskStatus::Success:
        return "Success";

    case TaskStatus::Failed:
        return "Failed";

    case TaskStatus::Cancelled:
        return "Cancelled";
    }

    throw std::logic_error(
        "unhandled task status");
}

std::optional<TaskStatus>
try_parse_task_status(
    const std::string& text) {
    if (text == "Created") {
        return TaskStatus::Created;
    }

    if (text == "Running") {
        return TaskStatus::Running;
    }

    if (text == "Success") {
        return TaskStatus::Success;
    }

    if (text == "Failed") {
        return TaskStatus::Failed;
    }

    if (text == "Cancelled") {
        return TaskStatus::Cancelled;
    }

    return std::nullopt;
}

class Task {
public:
    Task(
        const std::string& id,
        const std::string& description,
        const std::string& creator)
        : id_(id),
        description_(description),
        creator_(creator),
        status_(TaskStatus::Created),
        result_summary_(std::nullopt),
        error_message_(std::nullopt)
    {
        if (id_.empty()) {
            throw std::invalid_argument(
                "task id must not be empty");
        }

        if (description_.empty()) {
            throw std::invalid_argument(
                "task description must not be empty");
        }

        if (creator_.empty()) {
            throw std::invalid_argument(
                "task creator must not be empty");
        }
    }

    const std::string& id() const noexcept {
        return id_;
    }

    TaskStatus status() const noexcept {
        return status_;
    }

    const std::optional<std::string>&
        result_summary() const noexcept {
        return result_summary_;
    }

    void update_result_summary(
        const std::string& summary) {
        if (summary.empty()) {
            throw std::invalid_argument(
                "result summary must not be empty");
        }

        result_summary_ = summary;
    }

    std::string summary() const {
        std::string text =
            "["
            + task_status_to_string(status_)
            + "] "
            + id_
            + ": "
            + description_
            + ", creator="
            + creator_;

        if (result_summary_) {
            text += ", result=";
            text += *result_summary_;
        }
        else {
            text += ", result=<not generated>";
        }

        return text;
    }
    const std::optional<std::string>&
        error_message() const noexcept
    {
        return error_message_;
    }

    void update_error_message(
        const std::string& message)
    {
        if (message == "")
        {
            perror("error_message should have value");
            return;
        }
        else
        {
            error_message_ = message;
        }
    }

    void clear_error_message() noexcept
    {
        error_message_.reset();
    }

private:
    std::string id_;
    std::string description_;
    std::string creator_;
    TaskStatus status_;
    std::optional<std::string> result_summary_;
    std::optional<std::string> error_message_;
};

int main() {
    try {
        Task task{
            "TASK-001",
            "scan project for compile errors",
            "student"
        };

        std::cout << task.summary() << '\n';

        task.update_result_summary(
            "found 3 compile errors");

        std::cout << task.summary() << '\n';

        const auto parsed =
            try_parse_task_status("Running");

        if (parsed) {
            std::cout
                << "parsed status: "
                << task_status_to_string(*parsed)
                << '\n';
        }

        const auto invalid =
            try_parse_task_status("Unknown");

        if (!invalid) {
            std::cout
                << "Unknown is not a valid status"
                << '\n';
        }
    }
    catch (const std::exception& exception) {
        std::cerr
            << "error: "
            << exception.what()
            << '\n';

        return 1;
    }
    return 0;
}
