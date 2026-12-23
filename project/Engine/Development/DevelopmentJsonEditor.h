#pragma once
#if defined(_DEBUG) || defined(ENABLE_DEVELOPMENT_TOOLS)
#include <Windows.h>
#include <functional>
#include <memory>

class DevelopmentJsonEditor {
public:
    DevelopmentJsonEditor();
    ~DevelopmentJsonEditor();
    void Show(HWND owner, HFONT font, const std::function<void()>& reload);
    void Hide();
    void Finalize();
private:
    class Panel;
    std::unique_ptr<Panel> panel_;
};
#endif
