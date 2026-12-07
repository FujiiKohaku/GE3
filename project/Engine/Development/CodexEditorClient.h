#pragma once

#if defined(ENABLE_DEVELOPMENT_TOOLS)
#include <mutex>
#include <optional>
#include <string>
#include <thread>

class CodexEditorClient {
public:
    struct Result {
        std::string output;
        std::string error;
    };

    bool Start(std::string prompt);
    void Cancel();
    bool IsBusy() const;
    std::optional<Result> TakeResult();

private:
    mutable std::mutex mutex_;
    std::optional<Result> result_;
    bool busy_ = false;
    std::jthread worker_;
};
#endif
