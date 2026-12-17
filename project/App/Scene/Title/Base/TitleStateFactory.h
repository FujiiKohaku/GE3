// TitleViewState から対応する共有ステートオブジェクトを返すファクトリ（BaseTitleState との循環依存を防ぐ）。
#pragma once

#include "App/Scene/Title/Base/BaseTitleState.h"

// 指定状態に対応する共有の振る舞いを返す。状態オブジェクトを毎回作り直さない。
const BaseTitleState& GetTitleState(TitleViewState type);
