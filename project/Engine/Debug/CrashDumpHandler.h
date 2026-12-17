// 未処理例外（クラッシュ）発生時に MiniDump (.dmp) と簡易クラッシュレポート (.txt) を自動保存するハンドラ。
#pragma once

#include <string>

class CrashDumpHandler {
public:
    // WinMain の先頭で呼び出し、未処理例外フィルタを登録する。
    static void Install();

    // クラッシュレポートへ追記する現在状態（例: ステージ名やレール距離）を更新する。
    static void SetContextInfo(const std::string& contextInfo);
};
