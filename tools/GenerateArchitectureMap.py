#!/usr/bin/env python3
"""KohakuEngine App/ ブループリント風クラス図＆依存関係マップ生成ツール。

project/App/ 配下の C++ ヘッダ・ソースを解析し、
UE Blueprint 風のインタラクティブノードグラフ＋クラス中身覗き見機能付き
スタンドアロン HTML（docs/ArchitectureMap.html）を生成する。
"""

from __future__ import annotations

import json
import pathlib
import re
import sys
from collections import defaultdict
from datetime import datetime

REPO_ROOT = pathlib.Path(__file__).resolve().parent.parent
APP_ROOT = REPO_ROOT / "project" / "App"
OUTPUT_HTML = REPO_ROOT / "docs" / "ArchitectureMap.html"
NOTES_JSON = REPO_ROOT / "docs" / "ClassNotes.json"

CLASS_RE = re.compile(
    r"^\s*(?:class|struct)\s+(?:final\s+)?([A-Z][A-Za-z0-9_]*)\s*"
    r"(?:final\s*)?(?::\s*([^{;]+))?\s*\{",
    re.MULTILINE,
)
INCLUDE_APP_RE = re.compile(r'#include\s+"(App/[^"]+)"')
BASE_TOKEN_RE = re.compile(r"(?:public|protected|private)?\s*(?:virtual\s+)?([A-Za-z_][A-Za-z0-9_:]*)")
ACCESS_RE = re.compile(r"^\s*(public|private|protected)\s*:")
FUNC_RE = re.compile(r"^\s*(?:virtual\s+|static\s+|inline\s+|explicit\s+|constexpr\s+)*([A-Za-z_~][A-Za-z0-9_:<>*&\s]*?)\s*\(([^)]*)\)\s*(?:const)?\s*(?:override|final|= 0|= default|= delete)?\s*[;{]")
MEMBER_RE = re.compile(r"^\s*(?:const\s+|static\s+|mutable\s+|inline\s+)*([A-Za-z_][A-Za-z0-9_:<>*&\s]+?)\s+([a-zA-Z_][A-Za-z0-9_]*_)\s*(?:[={\[;]|$)")


def classify_layer(rel_posix: str) -> str:
    parts = rel_posix.split("/")
    if len(parts) >= 3 and parts[0] == "App":
        if parts[1] == "Scene":
            return f"Scene/{parts[2]}" if len(parts) >= 4 else "Scene"
        return parts[2] if parts[1] == "Game" else parts[1]
    return "App"


def infer_func_purpose(func_name: str, full_sig: str) -> str:
    """関数名・シグネチャから日本語の用途ラベルを自動推測する。"""
    name = func_name.split("::")[-1]
    low = name.lower()
    if name.startswith("~"):
        return "デストラクタ（終了・リソース解放）"
    if low in ("initialize", "init", "setup", "start", "onenter"):
        return "初期化・セットアップ"
    if low in ("finalize", "shutdown", "terminate", "onexit", "release"):
        return "終了処理・リソース解放"
    if low.startswith(("update", "tick", "step", "advance")):
        return "毎フレーム更新処理"
    if low.startswith(("draw", "render", "present", "submit")):
        return "描画・レンダリング処理"
    if low.startswith(("load", "reload", "parse", "read")):
        return "データ・JSON設定の読み込み"
    if low.startswith(("save", "write", "export", "dump")):
        return "データ・設定の保存/出力"
    if low.startswith(("create", "spawn", "build", "make", "generate", "add", "register")):
        return "生成・スポーン・登録処理"
    if low.startswith(("remove", "destroy", "delete", "clear", "kill", "despawn")):
        return "削除・クリア・破棄処理"
    if low.startswith(("reset", "restart", "rewind")):
        return "状態リセット・初期化戻し"
    if low.startswith(("get", "find", "fetch", "calc", "compute", "query")):
        return "値・状態の取得 / 計算 (Getter)"
    if low.startswith(("set", "apply", "assign", "enable", "disable", "toggle", "bind")):
        return "値・状態の設定 / 切替 (Setter)"
    if low.startswith(("is", "has", "can", "should", "check", "contains")):
        return "状態・条件の判定 (Bool)"
    if low.startswith(("on", "handle", "notify", "trigger", "dispatch")):
        return "イベント応答・コールバック処理"
    if "collision" in low or "hit" in low or "damage" in low:
        return "衝突・ヒット・ダメージ処理"
    if "debug" in low or "imgui" in low:
        return "デバッグ表示・開発ツール処理"
    if "input" in low or "key" in low or "mouse" in low:
        return "入力処理・操作反映"
    if "camera" in low or "aim" in low:
        return "カメラ・照準制御"
    if "audio" in low or "sound" in low or "bgm" in low or "se" in low or "play" in low:
        return "サウンド・再生制御"
    if "fire" in low or "shoot" in low or "attack" in low or "bullet" in low:
        return "攻撃・射撃・弾丸処理"
    if "move" in low or "steer" in low or "follow" in low:
        return "移動・挙動制御"
    if "const" in full_sig.split(")")[-1]:
        return "参照専用メンバ関数 (const)"
    return "メンバ関数"


def clean_comment_lines(lines: list[str]) -> str:
    cleaned: list[str] = []
    for ln in lines:
        s = ln.strip()
        s = re.sub(r"^///+!?|^//", "", s)
        s = re.sub(r"^/\*+|\*+/$|^\*", "", s).strip()
        s = re.sub(r"^@(?:brief|details|param|return)\s*", "", s)
        if s and not set(s) <= set("-=*#/"):
            cleaned.append(s)
    return "\n".join(cleaned).strip()


def extract_class_members(header_text: str) -> tuple[list[dict], list[dict], list[str]]:
    """ヘッダから public 関数・private/protected 関数（コメント＆用途付き）・メンバ変数を抽出する。"""
    pub_funcs: list[dict] = []
    priv_funcs: list[dict] = []
    members: list[str] = []
    access = "public"
    brace_depth = 0
    in_class = False
    pending_comments: list[str] = []
    in_block_comment = False

    for line_no, raw in enumerate(header_text.splitlines(), start=1):
        stripped = raw.strip()

        # ブロックコメント収集
        if in_block_comment:
            pending_comments.append(stripped)
            if "*/" in stripped:
                in_block_comment = False
            continue
        if stripped.startswith("/*"):
            pending_comments.append(stripped)
            if "*/" not in stripped:
                in_block_comment = True
            continue
        if stripped.startswith("//"):
            pending_comments.append(stripped)
            continue
        if not stripped:
            pending_comments.clear()
            continue

        inline_comment = ""
        if "//" in raw:
            code_part, inline_comment = raw.split("//", 1)
            line = code_part.strip()
            inline_comment = inline_comment.strip()
        else:
            line = stripped

        if not line:
            continue

        if not in_class and CLASS_RE.match(raw):
            in_class = True
            access = "public" if raw.lstrip().startswith("struct") else "private"
            brace_depth = line.count("{") - line.count("}")
            pending_comments.clear()
            continue

        if in_class:
            am = ACCESS_RE.match(line)
            if am and brace_depth == 1:
                access = am.group(1)
                pending_comments.clear()
            elif brace_depth == 1:
                if "(" in line and not line.startswith(("if", "for", "while", "switch", "return", "using", "friend")):
                    fm = FUNC_RE.match(line)
                    if fm:
                        head_part = re.sub(r"\s+", " ", fm.group(1).strip())
                        args_part = re.sub(r"\s+", " ", fm.group(2).strip())
                        full_sig = re.sub(r"\s+", " ", line.rstrip("{;").strip())
                        short_sig = f"{head_part}({args_part})"
                        if len(short_sig) > 72:
                            short_sig = short_sig[:69] + "..."
                        name_tokens = re.findall(r"[~A-Za-z_][A-Za-z0-9_]*", head_part)
                        func_name = name_tokens[-1] if name_tokens else head_part
                        cmt_parts = list(pending_comments)
                        if inline_comment:
                            cmt_parts.append(inline_comment)
                        comment_text = clean_comment_lines(cmt_parts)
                        func_obj = {
                            "sig": short_sig,
                            "fullSig": full_sig,
                            "name": func_name,
                            "comment": comment_text,
                            "purpose": infer_func_purpose(func_name, full_sig),
                            "line": line_no,
                            "access": access,
                        }
                        if access == "public":
                            if len(pub_funcs) < 32:
                                pub_funcs.append(func_obj)
                        else:
                            if len(priv_funcs) < 32:
                                priv_funcs.append(func_obj)
                    pending_comments.clear()
                elif "(" not in line and not line.startswith(("using", "friend", "enum", "struct", "class")):
                    mm = MEMBER_RE.match(line)
                    if mm and len(members) < 28:
                        members.append(f"{mm.group(1).strip()} {mm.group(2)}")
                    pending_comments.clear()
                else:
                    pending_comments.clear()
            else:
                pending_comments.clear()

            brace_depth += line.count("{") - line.count("}")
            if brace_depth <= 0:
                in_class = False
                pending_comments.clear()

    return pub_funcs, priv_funcs, members


def load_class_notes() -> dict[str, str]:
    """docs/ClassNotes.json から手動のクラス説明辞書を読み込む。"""
    if not NOTES_JSON.exists():
        return {}
    try:
        raw = json.loads(NOTES_JSON.read_text(encoding="utf-8"))
        if isinstance(raw, dict):
            return {
                str(k): str(v).strip()
                for k, v in raw.items()
                if not str(k).startswith("_") and isinstance(v, str) and v.strip()
            }
    except Exception:
        pass
    return {}


def extract_module_comment(header_text: str) -> str:
    """ヘッダ先頭コメント、または最初の class/struct 直前コメントを抽出する。"""
    lines = header_text.splitlines()

    # 1. class/struct 定義の直前コメントを優先チェック（よりクラス固有の説明になりやすい）
    class_cmt = ""
    pending: list[str] = []
    in_block = False
    for raw in lines:
        s = raw.strip()
        if in_block:
            pending.append(s)
            if "*/" in s:
                in_block = False
            continue
        if s.startswith("/*"):
            pending.append(s)
            if "*/" not in s:
                in_block = True
            continue
        if s.startswith("//"):
            pending.append(s)
            continue
        if not s:
            pending.clear()
            continue
        if CLASS_RE.match(raw):
            class_cmt = clean_comment_lines(pending)
            break
        pending.clear()

    # 2. ファイル先頭（#pragma once 前後）のコメント
    top_lines: list[str] = []
    in_block = False
    for raw in lines[:20]:
        s = raw.strip()
        if not s or s == "#pragma once":
            if top_lines:
                break
            continue
        if in_block:
            top_lines.append(s)
            if "*/" in s:
                in_block = False
                break
            continue
        if s.startswith("/*"):
            top_lines.append(s)
            if "*/" not in s:
                in_block = True
            else:
                break
            continue
        if s.startswith("//"):
            top_lines.append(s)
            continue
        break
    top_cmt = clean_comment_lines(top_lines)

    # 長くて情報量が多い方を優先（先頭コメントに要約があるケースが多い）
    if top_cmt and class_cmt:
        return top_cmt if len(top_cmt) >= len(class_cmt) else class_cmt
    return top_cmt or class_cmt


LAYER_ROLE_TEXT = {
    "Scene/Application": "アプリケーション全体・起動ループ",
    "Scene/Gameplay": "ゲーム本編の進行・戦闘フロー",
    "Scene/Title": "タイトル画面・モード選択・背景演出",
    "Scene/Result": "クリア・ゲームオーバーなどのリザルト画面",
    "Scene/Loading": "ステージ読み込み・ローディング画面",
    "Scene/Common": "シーン共通の基盤・遷移制御",
    "Scene/Test": "検証・テスト用シーン",
    "Player": "プレイヤー自機の操作・武器・挙動",
    "Enemy": "通常敵のAI・移動・攻撃・生成",
    "Boss": "ボス敵の行動パターン・演出・戦闘",
    "Gimmick": "ステージギミック・ハザード・アイテム・環境オブジェクト",
    "Stage": "ステージ構成・レール・環境演出",
    "UI": "HUD・メニュー・画面UI表示",
    "Camera": "ゲームプレイ用カメラ制御",
    "Collision": "当たり判定・衝突応答",
    "Tutorial": "チュートリアル進行・QTE・通信パネル",
    "Config": "SettingsJson からの設定読み込み・データ保持",
    "Common": "複数システムから参照される共通処理・ユーティリティ",
}


def build_auto_summary(
    mod: dict,
    classes: dict[str, dict],
    deps: list[str],
    used_by: list[str],
    modules: dict[str, dict],
) -> str:
    """コメントや辞書がないモジュール向けに、構造情報から日本語の役割説明を自動生成する。"""
    layer_desc = LAYER_ROLE_TEXT.get(mod["layer"], f"{mod['layer']} レイヤー")
    name = mod["name"]

    # 継承情報
    inherit_parts: list[str] = []
    for cn in mod["classes"][:2]:
        c = classes.get(cn)
        if not c:
            continue
        if c["bases"]:
            inherit_parts.append(f"{', '.join(c['bases'][:2])} を継承")
        if c["children"]:
            inherit_parts.append(f"{len(c['children'])} クラスの基底")

    # 名前からの役割ヒント
    low = name.lower()
    role_hint = ""
    if "config" in low or "settings" in low:
        role_hint = "JSON設定値の読み込みと参照提供を行う"
    elif "factory" in low:
        role_hint = "条件や種別に応じてインスタンスを生成するファクトリ"
    elif "spawner" in low:
        role_hint = "配置データやタイミングに応じてオブジェクトを出現させる"
    elif "manager" in low or "system" in low:
        role_hint = "関連オブジェクトの生成・更新・状態管理を統括する"
    elif "controller" in low:
        role_hint = "入力や状態に応じた挙動制御を担当する"
    elif "hud" in low or "ui" in low or "banner" in low or "panel" in low:
        role_hint = "画面上のUI要素のレイアウトと描画を担当する"
    elif "bullet" in low or "weapon" in low:
        role_hint = "弾丸・攻撃判定・射撃挙動を扱う"
    elif "helper" in low or "util" in low:
        role_hint = "共通して使われる補助関数群を提供する"

    # 主要な公開関数の用途を集計
    purposes: list[str] = []
    for f in mod["publicFuncs"]:
        p = f.get("purpose", "")
        if p and p not in ("メンバ関数", "参照専用メンバ関数 (const)") and p not in purposes:
            purposes.append(p)
        if len(purposes) >= 3:
            break

    parts: list[str] = []
    head = f"{layer_desc}を担当するモジュール"
    if inherit_parts:
        head += f"（{' / '.join(inherit_parts)}）"
    parts.append(head + "。")
    if role_hint:
        parts.append(role_hint + "。")
    if purposes:
        parts.append(f"主な処理: {' / '.join(purposes)}。")

    rel_parts: list[str] = []
    if used_by:
        sample = modules[used_by[0]]["name"]
        rel_parts.append(f"{sample} など {len(used_by)} 箇所から参照" if len(used_by) > 1 else f"{sample} から参照")
    if deps:
        sample = modules[deps[0]]["name"]
        rel_parts.append(f"{sample} など {len(deps)} 件に依存" if len(deps) > 1 else f"{sample} に依存")
    if rel_parts:
        parts.append("、".join(rel_parts) + "。")

    return "".join(parts)


CPP_METHOD_DEF_RE = re.compile(
    r"^\s*(?:[\w:<>*&\s]+?\s+)?([A-Z][A-Za-z0-9_]*)::([~A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*(?:const)?\s*(?:noexcept)?\s*(?::[^{]*)?\{"
)
CALL_EXPR_RE = re.compile(
    r"(?:([A-Za-z_][A-Za-z0-9_]*)\s*(?:->|\.)\s*([A-Za-z_][A-Za-z0-9_]*)\s*\()"
    r"|(?:([A-Z][A-Za-z0-9_]*)::GetInstance\(\)\s*(?:->|\.)\s*([A-Za-z_][A-Za-z0-9_]*)\s*\()"
    r"|(?:([A-Z][A-Za-z0-9_]*)::([A-Za-z_][A-Za-z0-9_]*)\s*\()"
    r"|(?<![A-Za-z0-9_.:>])([A-Z][A-Za-z0-9_]*)\s*\("
)
CONTROL_KEYWORDS = {
    "if", "for", "while", "switch", "catch", "return", "sizeof", "alignof", "decltype",
    "static_cast", "dynamic_cast", "const_cast", "reinterpret_cast", "std", "Vector2", "Vector3", "Vector4",
    "Matrix4x4", "ImGui", "Logger", "ProfilerScope", "FpsScope",
}


def extract_member_type_map(members: list[str], class_to_mod: dict[str, str]) -> dict[str, tuple[str, str]]:
    """メンバ変数宣言文字列から { 変数名: (型名, モジュールID) } を抽出する。"""
    mapping: dict[str, tuple[str, str]] = {}
    for decl in members:
        parts = decl.rsplit(" ", 1)
        if len(parts) != 2:
            continue
        type_str, var_name = parts[0], parts[1]
        # std::unique_ptr<Foo>, std::vector<std::unique_ptr<Foo>>, Foo* などから既知クラス名を拾う
        tokens = re.findall(r"[A-Z][A-Za-z0-9_]*", type_str)
        for tok in reversed(tokens):
            if tok in class_to_mod:
                mapping[var_name] = (tok, class_to_mod[tok])
                break
    return mapping


def strip_cpp_strings_and_comments(line: str) -> str:
    s = line.split("//", 1)[0]
    s = re.sub(r'"(?:\\.|[^"\\])*"', '""', s)
    return s


def extract_all_call_flows(
    all_paths: list[pathlib.Path],
    modules: dict[str, dict],
    classes: dict[str, dict],
    header_to_mod: dict[str, str],
) -> dict[str, list[dict]]:
    """全 .cpp から各クラス関数の呼び出し順（コールフロー）と逆引きを抽出する。"""
    class_to_mod: dict[str, str] = {}
    for cname, cinfo in classes.items():
        mid = header_to_mod.get(cinfo["header"])
        if mid:
            class_to_mod[cname] = mid

    # 各モジュールのメンバ型マップと自クラス関数名セットを構築
    mod_member_types: dict[str, dict[str, tuple[str, str]]] = {}
    mod_known_funcs: dict[str, set[str]] = {}
    for mid, mod in modules.items():
        mod_member_types[mid] = extract_member_type_map(mod.get("members", []), class_to_mod)
        fnames = {f["name"] for f in mod.get("publicFuncs", [])} | {f["name"] for f in mod.get("privateFuncs", [])}
        mod_known_funcs[mid] = fnames

    # raw_flows[mid][funcName] = { line, file, calls: [...] }
    raw_flows: dict[str, dict[str, dict]] = defaultdict(dict)

    for path in all_paths:
        if path.suffix != ".cpp":
            continue
        rel = path.relative_to(REPO_ROOT / "project").as_posix()
        text = path.read_text(encoding="utf-8", errors="ignore")
        lines = text.splitlines()

        i = 0
        n = len(lines)
        while i < n:
            line = lines[i]
            # 複数行にまたがる関数ヘッダを最大3行結合して判定
            candidate = line
            end_hdr = i
            if "::" in line and "(" in line and "{" not in line and ";" not in line and i + 1 < n:
                for look in range(1, 4):
                    if i + look >= n:
                        break
                    candidate += " " + lines[i + look].strip()
                    end_hdr = i + look
                    if "{" in lines[i + look] or ";" in lines[i + look]:
                        break
            m = CPP_METHOD_DEF_RE.match(candidate)
            if not m:
                i += 1
                continue

            cls_name, func_name = m.group(1), m.group(2)
            mid = class_to_mod.get(cls_name)
            start_line = i + 1

            # 関数本体の終端ブレースを探す
            brace_depth = strip_cpp_strings_and_comments(candidate).count("{") - strip_cpp_strings_and_comments(candidate).count("}")
            body_lines: list[tuple[int, str]] = []
            j = end_hdr + 1
            while j < n and brace_depth > 0:
                clean = strip_cpp_strings_and_comments(lines[j])
                body_lines.append((j + 1, clean))
                brace_depth += clean.count("{") - clean.count("}")
                j += 1

            if mid and not func_name.startswith("~"):
                member_types = mod_member_types.get(mid, {})
                known_funcs = mod_known_funcs.get(mid, set())
                calls: list[dict] = []
                seen_keys: set[tuple[str, str, str]] = set()

                for ln_no, code in body_lines:
                    if not code.strip():
                        continue
                    for cm in CALL_EXPR_RE.finditer(code):
                        obj_var, obj_fn, inst_cls, inst_fn, stat_cls, stat_fn, bare_fn = cm.groups()
                        if inst_cls and inst_fn:
                            t_mid = class_to_mod.get(inst_cls)
                            if t_mid and t_mid != mid:
                                key = ("ext", t_mid, inst_fn)
                                if key not in seen_keys:
                                    seen_keys.add(key)
                                    calls.append({
                                        "kind": "external",
                                        "targetModId": t_mid,
                                        "targetClass": inst_cls,
                                        "func": inst_fn,
                                        "expr": f"{inst_cls}::GetInstance()->{inst_fn}()",
                                        "line": ln_no,
                                    })
                        elif stat_cls and stat_fn:
                            t_mid = class_to_mod.get(stat_cls)
                            if t_mid and t_mid != mid:
                                key = ("ext", t_mid, stat_fn)
                                if key not in seen_keys:
                                    seen_keys.add(key)
                                    calls.append({
                                        "kind": "external",
                                        "targetModId": t_mid,
                                        "targetClass": stat_cls,
                                        "func": stat_fn,
                                        "expr": f"{stat_cls}::{stat_fn}()",
                                        "line": ln_no,
                                    })
                        elif obj_var and obj_fn:
                            if obj_var in member_types:
                                t_cls, t_mid = member_types[obj_var]
                                key = ("ext", t_mid, obj_fn)
                                if key not in seen_keys:
                                    seen_keys.add(key)
                                    calls.append({
                                        "kind": "external",
                                        "targetModId": t_mid,
                                        "targetClass": t_cls,
                                        "func": obj_fn,
                                        "expr": f"{obj_var}->{obj_fn}()",
                                        "line": ln_no,
                                    })
                        elif bare_fn:
                            if bare_fn in CONTROL_KEYWORDS or bare_fn == func_name:
                                continue
                            if bare_fn in known_funcs:
                                key = ("self", mid, bare_fn)
                                if key not in seen_keys:
                                    seen_keys.add(key)
                                    calls.append({
                                        "kind": "self",
                                        "targetModId": mid,
                                        "targetClass": cls_name,
                                        "func": bare_fn,
                                        "expr": f"{bare_fn}()",
                                        "line": ln_no,
                                    })
                        if len(calls) >= 28:
                            break
                    if len(calls) >= 28:
                        break

                if func_name not in raw_flows[mid] or len(calls) > len(raw_flows[mid][func_name]["calls"]):
                    raw_flows[mid][func_name] = {
                        "name": func_name,
                        "line": start_line,
                        "file": rel,
                        "calls": calls,
                        "calledBy": [],
                    }
            i = max(i + 1, j)

    # 逆引き（calledBy）を構築
    for mid, fdict in raw_flows.items():
        mod_name = modules[mid]["name"]
        for fname, info in fdict.items():
            for c in info["calls"]:
                t_mid = c["targetModId"]
                t_fn = c["func"]
                if t_mid in raw_flows and t_fn in raw_flows[t_mid]:
                    caller_entry = {"modId": mid, "modName": mod_name, "func": fname}
                    cb = raw_flows[t_mid][t_fn]["calledBy"]
                    if caller_entry not in cb and len(cb) < 16:
                        cb.append(caller_entry)

    # 主要エントリー関数を優先ソートしてリスト化
    priority = {
        "Initialize": 0, "Update": 1, "Draw3D": 2, "Draw2D": 3, "Draw": 4,
        "DrawShadow": 5, "SubmitRaytracingScene": 6, "SubmitRaytracing": 7,
        "HandleInput": 8, "CheckCollision": 9, "Finalize": 10,
    }
    result: dict[str, list[dict]] = {}
    for mid, fdict in raw_flows.items():
        ordered = sorted(
            fdict.values(),
            key=lambda x: (priority.get(x["name"], 50), -len(x["calls"]), x["name"]),
        )
        # 呼び出しがあるか、他から呼ばれている関数を最大36件まで保持
        filtered = [x for x in ordered if x["calls"] or x["calledBy"] or x["name"] in priority][:36]
        if filtered:
            result[mid] = filtered
    return result


def parse_app_codebase() -> dict:
    class_notes = load_class_notes()
    files: dict[str, dict] = {}
    classes: dict[str, dict] = {}
    file_to_classes: dict[str, list[str]] = defaultdict(list)

    all_paths = sorted(p for p in APP_ROOT.rglob("*") if p.is_file() and p.suffix in (".h", ".cpp"))

    for path in all_paths:
        rel = path.relative_to(REPO_ROOT / "project").as_posix()
        text = path.read_text(encoding="utf-8", errors="ignore")
        lines_list = text.splitlines()
        line_count = len(lines_list)
        includes = sorted(set(INCLUDE_APP_RE.findall(text)))
        layer = classify_layer(rel)

        files[rel] = {
            "path": rel,
            "name": path.name,
            "stem": path.stem,
            "ext": path.suffix,
            "layer": layer,
            "lines": line_count,
            "includes": includes,
            "sourcePreview": "\n".join(lines_list[:400]) if path.suffix == ".h" else "",
            "cppPreview": "\n".join(lines_list[:350]) if path.suffix == ".cpp" else "",
        }

        if path.suffix == ".h":
            pub_funcs, priv_funcs, members = extract_class_members(text)
            files[rel]["publicFuncs"] = pub_funcs
            files[rel]["privateFuncs"] = priv_funcs
            files[rel]["members"] = members
            files[rel]["docComment"] = extract_module_comment(text)
            for m in CLASS_RE.finditer(text):
                cls_name = m.group(1)
                bases_raw = m.group(2) or ""
                bases: list[str] = []
                for chunk in bases_raw.split(","):
                    chunk = chunk.strip()
                    if not chunk:
                        continue
                    chunk = re.sub(r"<[^>]*>", "", chunk)
                    bm = BASE_TOKEN_RE.search(chunk)
                    if bm:
                        base_name = bm.group(1).split("::")[-1]
                        if base_name and base_name != cls_name:
                            bases.append(base_name)
                if cls_name not in classes:
                    classes[cls_name] = {
                        "name": cls_name,
                        "header": rel,
                        "layer": layer,
                        "bases": bases,
                        "children": [],
                        "lines": line_count,
                    }
                    file_to_classes[rel].append(cls_name)

    modules: dict[str, dict] = {}
    for rel, info in files.items():
        if info["ext"] == ".h":
            key = rel[:-2]
            modules[key] = {
                "id": key,
                "name": info["stem"],
                "layer": info["layer"],
                "header": rel,
                "cpp": None,
                "lines": info["lines"],
                "includes": set(info["includes"]),
                "classes": file_to_classes.get(rel, []),
                "publicFuncs": info.get("publicFuncs", []),
                "privateFuncs": info.get("privateFuncs", []),
                "members": info.get("members", []),
                "docComment": info.get("docComment", ""),
                "sourcePreview": info.get("sourcePreview", ""),
                "cppPreview": "",
            }

    for rel, info in files.items():
        if info["ext"] == ".cpp":
            key = rel[:-4]
            if key in modules:
                modules[key]["cpp"] = rel
                modules[key]["lines"] += info["lines"]
                modules[key]["includes"].update(info["includes"])
                modules[key]["cppPreview"] = info.get("cppPreview", "")
            else:
                modules[rel] = {
                    "id": rel,
                    "name": info["stem"],
                    "layer": info["layer"],
                    "header": None,
                    "cpp": rel,
                    "lines": info["lines"],
                    "includes": set(info["includes"]),
                    "classes": [],
                    "publicFuncs": [],
                    "privateFuncs": [],
                    "members": [],
                    "docComment": "",
                    "sourcePreview": "",
                    "cppPreview": info.get("cppPreview", ""),
                }

    header_to_mod = {m["header"]: mid for mid, m in modules.items() if m["header"]}
    edges: list[dict] = []
    out_adj: dict[str, set[str]] = defaultdict(set)
    in_adj: dict[str, set[str]] = defaultdict(set)

    # Also track inheritance edges between modules
    inherit_edges: set[tuple[str, str]] = set()
    for cname, cinfo in classes.items():
        child_mod = header_to_mod.get(cinfo["header"])
        for b in cinfo["bases"]:
            if b in classes:
                classes[b]["children"].append(cname)
                base_mod = header_to_mod.get(classes[b]["header"])
                if child_mod and base_mod and child_mod != base_mod:
                    inherit_edges.add((child_mod, base_mod))
    for cinfo in classes.values():
        cinfo["children"].sort()

    for mid, mod in modules.items():
        for inc in sorted(mod["includes"]):
            target = header_to_mod.get(inc)
            if target and target != mid:
                kind = "inherit" if (mid, target) in inherit_edges else "include"
                edges.append({"from": mid, "to": target, "kind": kind})
                out_adj[mid].add(target)
                in_adj[target].add(mid)

    cycles: list[list[str]] = []
    seen_pairs: set[tuple[str, str]] = set()
    for a, targets in out_adj.items():
        for b in targets:
            if a in out_adj.get(b, set()):
                pair = tuple(sorted((a, b)))
                if pair not in seen_pairs:
                    seen_pairs.add(pair)
                    cycles.append([modules[pair[0]]["name"], modules[pair[1]]["name"]])

    call_flows_by_mod = extract_all_call_flows(all_paths, modules, classes, header_to_mod)

    module_list = []
    for mid, mod in sorted(modules.items()):
        deps = sorted(out_adj.get(mid, set()))
        used_by = sorted(in_adj.get(mid, set()))

        # ハイブリッド説明決定: 1. 辞書JSON -> 2. ソース内コメント -> 3. 構造から自動生成
        manual_note = class_notes.get(mod["name"])
        if not manual_note:
            for cn in mod["classes"]:
                if cn in class_notes:
                    manual_note = class_notes[cn]
                    break
        if manual_note:
            summary = manual_note
            summary_source = "manual"
        elif mod.get("docComment"):
            summary = mod["docComment"]
            summary_source = "comment"
        else:
            summary = build_auto_summary(mod, classes, deps, used_by, modules)
            summary_source = "auto"

        module_list.append({
            "id": mid,
            "name": mod["name"],
            "layer": mod["layer"],
            "header": mod["header"],
            "cpp": mod["cpp"],
            "lines": mod["lines"],
            "classes": mod["classes"],
            "summary": summary,
            "summarySource": summary_source,
            "publicFuncs": mod["publicFuncs"],
            "privateFuncs": mod["privateFuncs"],
            "members": mod["members"],
            "sourcePreview": mod["sourcePreview"],
            "cppPreview": mod["cppPreview"],
            "callFlows": call_flows_by_mod.get(mid, []),
            "deps": deps,
            "usedBy": used_by,
        })

    return {
        "generatedAt": datetime.now().strftime("%Y-%m-%d %H:%M:%S"),
        "stats": {
            "totalFiles": len(files),
            "totalModules": len(module_list),
            "totalClasses": len(classes),
            "totalEdges": len(edges),
            "directCycles": len(cycles),
        },
        "cycles": cycles,
        "classNotes": class_notes,
        "modules": module_list,
        "edges": edges,
        "classes": sorted(classes.values(), key=lambda x: (x["layer"], x["name"])),
    }


HTML_TEMPLATE = r"""<!DOCTYPE html>
<html lang="ja">
<head>
<meta charset="utf-8" />
<title>KohakuEngine - Blueprint Architecture Map</title>
<style>
  :root {
    --bg: #0c1118;
    --grid-minor: rgba(255,255,255,0.035);
    --grid-major: rgba(255,255,255,0.08);
    --panel: #121926;
    --card: #192334;
    --border: #2a3952;
    --text: #e8f0fc;
    --muted: #8ea3c2;
    --cyan: #38bdf8;
    --orange: #fb923c;
    --gold: #facc15;
    --green: #34d399;
    --danger: #f87171;
  }
  * { box-sizing: border-box; }
  body {
    margin: 0; font-family: "Meiryo UI", "Segoe UI", sans-serif;
    background: var(--bg); color: var(--text); display: flex; flex-direction: column; height: 100vh; overflow: hidden;
  }
  header {
    padding: 10px 18px; background: var(--panel); border-bottom: 1px solid var(--border);
    display: flex; align-items: center; gap: 12px; flex-wrap: wrap; z-index: 10;
  }
  header h1 { margin: 0; font-size: 16px; color: var(--cyan); letter-spacing: 0.4px; }
  .pill { font-size: 11.5px; padding: 3px 9px; border-radius: 999px; background: var(--card); border: 1px solid var(--border); }
  .pill.warn { border-color: var(--danger); color: var(--danger); }
  .pill.ok { border-color: var(--green); color: var(--green); }
  .tabs { display: flex; gap: 6px; margin-left: auto; }
  .btn {
    background: var(--card); color: var(--text); border: 1px solid var(--border);
    padding: 5px 12px; border-radius: 6px; cursor: pointer; font-size: 12.5px;
  }
  .btn:hover { border-color: var(--cyan); }
  .btn.active { background: var(--cyan); color: #06131f; font-weight: bold; border-color: var(--cyan); }
  .toolbar {
    padding: 7px 18px; background: #0e1522; border-bottom: 1px solid var(--border);
    display: flex; gap: 10px; align-items: center; flex-wrap: wrap; z-index: 10;
  }
  .toolbar input, .toolbar select {
    background: var(--card); color: var(--text); border: 1px solid var(--border);
    padding: 5px 10px; border-radius: 6px; font-size: 12.5px;
  }
  .toolbar input { width: 230px; }
  .legend { display: flex; gap: 12px; font-size: 11.5px; color: var(--muted); margin-left: auto; align-items: center; }
  .dot { width: 9px; height: 9px; border-radius: 50%; display: inline-block; margin-right: 4px; }
  main { flex: 1; display: flex; min-height: 0; position: relative; }

  /* Blueprint Canvas */
  #bpContainer {
    flex: 1; position: relative; overflow: hidden; cursor: grab; user-select: none;
    background-color: var(--bg);
    background-image:
      linear-gradient(var(--grid-major) 1px, transparent 1px),
      linear-gradient(90deg, var(--grid-major) 1px, transparent 1px),
      linear-gradient(var(--grid-minor) 1px, transparent 1px),
      linear-gradient(90deg, var(--grid-minor) 1px, transparent 1px);
    background-size: 120px 120px, 120px 120px, 24px 24px, 24px 24px;
  }
  #bpContainer.panning { cursor: grabbing; }
  #bpWorld { position: absolute; left: 0; top: 0; transform-origin: 0 0; }
  #bpWires { position: absolute; left: 0; top: 0; overflow: visible; pointer-events: none; }

  /* Blueprint Node */
  .bp-node {
    position: absolute; width: 224px; border-radius: 9px;
    background: rgba(20, 29, 43, 0.94); border: 1.5px solid #2e415f;
    box-shadow: 0 6px 18px rgba(0,0,0,0.45);
    transition: box-shadow 0.22s ease, opacity 0.24s ease, border-color 0.2s ease, transform 0.22s cubic-bezier(0.22, 1, 0.36, 1);
    will-change: transform, opacity;
  }
  .bp-node:hover { border-color: #7dd3fc; transform: translateY(-2px); z-index: 5; }
  .bp-node.selected { border-color: #fff; box-shadow: 0 0 0 2px var(--cyan), 0 0 26px rgba(56,189,248,0.45); transform: translateY(-3px) scale(1.02); z-index: 10; }
  .bp-node.rel-out { border-color: var(--cyan); box-shadow: 0 0 16px rgba(56,189,248,0.35); z-index: 6; }
  .bp-node.rel-in { border-color: var(--orange); box-shadow: 0 0 16px rgba(251,146,60,0.35); z-index: 6; }
  .bp-node.dimmed { opacity: 0.16; }
  .bp-node.dragging { transition: none; transform: scale(1.02); z-index: 20; }
  .bp-node.flow-target { border-color: #34d399; box-shadow: 0 0 18px rgba(52,211,153,0.45); z-index: 8; }
  .bp-order-badge {
    position: absolute; top: -10px; right: -10px; min-width: 24px; height: 22px; padding: 0 6px;
    border-radius: 999px; background: #10b981; color: #052e16; font-size: 11px; font-weight: bold;
    display: none; align-items: center; justify-content: center;
    border: 2px solid #0b111c; box-shadow: 0 2px 8px rgba(0,0,0,0.5);
  }
  .bp-node.flow-target .bp-order-badge { display: flex; }
  .bp-head {
    padding: 6px 10px; border-radius: 7px 7px 0 0; font-size: 12.5px; font-weight: bold;
    color: #fff; display: flex; justify-content: space-between; align-items: center;
    cursor: move; text-shadow: 0 1px 2px rgba(0,0,0,0.6);
  }
  .bp-head .layer-tag { font-size: 10px; opacity: 0.85; font-weight: normal; }
  .bp-body { padding: 7px 10px; font-size: 11px; color: var(--muted); display: flex; justify-content: space-between; align-items: center; }
  .pin-row { display: flex; align-items: center; gap: 5px; }
  .pin { width: 9px; height: 9px; border-radius: 50%; border: 2px solid; display: inline-block; }
  .pin.in { border-color: var(--orange); background: rgba(251,146,60,0.25); }
  .pin.out { border-color: var(--cyan); background: rgba(56,189,248,0.25); }
  .bp-funcs {
    padding: 0 10px 7px; font-size: 10.5px; color: #9ec5e8; border-top: 1px solid rgba(255,255,255,0.06);
    margin-top: 2px; padding-top: 5px;
  }
  .bp-funcs div { white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
  @keyframes fadeInSoft {
    from { opacity: 0; transform: translateY(4px); }
    to { opacity: 1; transform: translateY(0); }
  }
  @keyframes detailSlideIn {
    from { opacity: 0; transform: translateY(-4px); }
    to { opacity: 1; transform: translateY(0); }
  }
  .bp-group-label {
    position: absolute; pointer-events: none;
    font-size: 13px; font-weight: bold; letter-spacing: 0.4px;
    color: #cbd5e1; background: rgba(17, 24, 39, 0.88);
    border: 1px solid #334155; border-left: 4px solid var(--cyan);
    border-radius: 6px; padding: 5px 12px; white-space: nowrap;
    box-shadow: 0 4px 12px rgba(0,0,0,0.35);
    animation: fadeInSoft 0.28s cubic-bezier(0.22, 1, 0.36, 1);
  }
  .bp-group-box {
    position: absolute; pointer-events: none; border-radius: 14px;
    background: rgba(18, 27, 42, 0.56);
    border: 1.5px solid rgba(148, 163, 184, 0.25);
    box-shadow: inset 0 0 40px rgba(0,0,0,0.22);
    animation: fadeInSoft 0.32s cubic-bezier(0.22, 1, 0.36, 1);
  }
  .bp-group-box-title {
    padding: 8px 14px; font-size: 14px; font-weight: bold; letter-spacing: 0.5px;
    color: #f1f5f9; border-radius: 12px 12px 0 0;
    border-bottom: 1px solid rgba(255,255,255,0.08);
    display: flex; justify-content: space-between; align-items: center;
  }

  /* Resizable Class Peek Inspector Sidebar */
  #resizer {
    width: 7px; cursor: col-resize; background: #182334; border-left: 1px solid var(--border);
    transition: background 0.15s; z-index: 15; flex-shrink: 0; position: relative;
  }
  #resizer:hover, #resizer.dragging { background: var(--cyan); }
  #resizer::after {
    content: "⋮"; position: absolute; top: 50%; left: 50%; transform: translate(-50%, -50%);
    color: var(--muted); font-size: 14px; pointer-events: none;
  }
  .sidebar {
    width: 480px; min-width: 300px; max-width: 82vw; flex-shrink: 0;
    background: var(--panel); display: flex; flex-direction: column; z-index: 10; overflow: hidden;
    transition: width 0.26s cubic-bezier(0.22, 1, 0.36, 1);
  }
  .sidebar.resizing { transition: none; }
  .sb-top {
    padding: 12px 16px 8px; border-bottom: 1px solid var(--border); background: #141e2e; flex-shrink: 0;
  }
  .class-summary-box {
    margin-top: 8px; padding: 8px 11px; border-radius: 7px;
    background: #0e1624; border: 1px solid var(--border); border-left: 3px solid var(--cyan);
    font-size: 12px; line-height: 1.55; color: #dbeafe;
  }
  .summary-head {
    display: flex; align-items: center; justify-content: space-between; gap: 6px;
    margin-bottom: 4px; font-size: 11px; color: var(--muted);
  }
  .src-badge {
    font-size: 10px; padding: 1px 6px; border-radius: 999px; border: 1px solid;
  }
  .src-badge.manual { border-color: #a78bfa; color: #ddd6fe; background: rgba(139,92,246,0.18); }
  .src-badge.comment { border-color: #34d399; color: #a7f3d0; background: rgba(52,211,153,0.14); }
  .src-badge.auto { border-color: #64748b; color: #cbd5e1; background: rgba(100,116,139,0.16); }
  .copy-note-btn {
    background: transparent; color: var(--muted); border: 1px solid var(--border);
    border-radius: 4px; padding: 1px 6px; font-size: 10px; cursor: pointer;
  }
  .copy-note-btn:hover { border-color: var(--cyan); color: var(--text); }
  .note-editor-area {
    width: 100%; min-height: 70px; margin-top: 6px; padding: 6px 8px;
    background: #080d16; color: var(--text); border: 1px solid var(--cyan);
    border-radius: 5px; font-family: "Meiryo UI", sans-serif; font-size: 12px;
    line-height: 1.5; resize: vertical;
  }
  .note-editor-actions { display: flex; gap: 6px; margin-top: 6px; justify-content: flex-end; }
  .sb-title-row { display: flex; justify-content: space-between; align-items: center; gap: 8px; flex-wrap: wrap; }
  .sidebar h2 { margin: 0; font-size: 17px; color: var(--cyan); word-break: break-all; }
  .sb-actions { display: flex; gap: 5px; }
  .sb-subtabs { display: flex; gap: 6px; margin-top: 10px; }
  .sb-subtab {
    flex: 1; text-align: center; padding: 6px 8px; font-size: 12px; border-radius: 6px;
    background: var(--card); border: 1px solid var(--border); color: var(--text); cursor: pointer;
  }
  .sb-subtab.active { background: var(--cyan); color: #06131f; font-weight: bold; border-color: var(--cyan); }
  .sb-body {
    flex: 1; overflow-y: auto; padding: 12px 16px 24px; min-height: 0;
  }
  .sb-body.code-mode { padding: 0; display: flex; flex-direction: column; }
  .sidebar h3 {
    margin: 14px 0 6px; font-size: 12px; color: var(--muted); letter-spacing: 0.4px;
    border-bottom: 1px solid var(--border); padding-bottom: 4px;
  }
  .sidebar h3:first-child { margin-top: 2px; }
  .meta { font-size: 11.5px; color: var(--muted); word-break: break-all; margin-top: 3px; }
  .chip-list { display: flex; flex-wrap: wrap; gap: 6px; }
  .chip {
    font-size: 12px; padding: 4px 9px; border-radius: 5px; cursor: pointer;
    background: var(--card); border: 1px solid var(--border);
  }
  .chip.out { border-color: var(--cyan); color: #bae6fd; }
  .chip.in { border-color: var(--orange); color: #fed7aa; }
  .chip:hover { filter: brightness(1.25); }
  .member-list {
    margin: 0; list-style: none; font-family: Consolas, "Cascadia Code", monospace;
    font-size: 12px; line-height: 1.55; background: #0b111c;
    border: 1px solid var(--border); border-radius: 7px; padding: 8px 10px;
    overflow-x: auto;
  }
  .member-list li { padding: 2px 0; color: #dbeafe; white-space: pre; }
  .member-list li.pub { color: #7dd3fc; }
  .member-list li.priv { color: #94a3b8; }
  .func-item {
    cursor: pointer; border-radius: 5px; padding: 4px 6px !important;
    transition: background 0.18s ease; white-space: normal !important;
  }
  .func-item:hover { background: rgba(56, 189, 248, 0.12); }
  .func-item.open { background: rgba(56, 189, 248, 0.16); }
  .func-row { display: flex; align-items: center; gap: 6px; font-family: Consolas, "Cascadia Code", monospace; }
  .func-sig { overflow: hidden; text-overflow: ellipsis; white-space: nowrap; flex: 1; }
  .func-badge {
    font-family: "Meiryo UI", sans-serif; font-size: 10.5px; padding: 1px 6px;
    border-radius: 999px; flex-shrink: 0;
    background: rgba(52, 211, 153, 0.16); border: 1px solid rgba(52, 211, 153, 0.45); color: #6ee7b7;
  }
  .func-chevron {
    font-size: 10px; color: #64748b; flex-shrink: 0; display: inline-block;
    transition: transform 0.24s cubic-bezier(0.22, 1, 0.36, 1), color 0.18s ease;
  }
  .func-item.open .func-chevron { transform: rotate(180deg); color: var(--cyan); }
  .func-detail-wrap {
    display: grid; grid-template-rows: 0fr; opacity: 0;
    transition: grid-template-rows 0.26s cubic-bezier(0.22, 1, 0.36, 1), opacity 0.2s ease;
  }
  .func-item.open .func-detail-wrap { grid-template-rows: 1fr; opacity: 1; }
  .func-detail-inner { overflow: hidden; min-height: 0; }
  .func-detail {
    margin: 6px 0 4px 10px; padding: 8px 10px; border-radius: 6px;
    background: #111a29; border-left: 3px solid var(--cyan);
    font-family: "Meiryo UI", "Segoe UI", sans-serif; font-size: 12px; color: var(--text);
    line-height: 1.55;
  }
  .func-comment-box {
    background: rgba(52, 211, 153, 0.08); border: 1px solid rgba(52, 211, 153, 0.35);
    border-radius: 5px; padding: 6px 9px; margin-bottom: 6px; color: #d1fae5; white-space: pre-wrap;
  }
  .func-purpose-row { display: flex; align-items: center; justify-content: space-between; gap: 8px; flex-wrap: wrap; }
  .func-fullsig {
    margin-top: 6px; padding: 5px 8px; border-radius: 4px; background: #080d16;
    font-family: Consolas, "Cascadia Code", monospace; font-size: 11.5px; color: #bae6fd;
    word-break: break-all; white-space: pre-wrap;
  }
  .flow-func-bar { display: flex; flex-wrap: wrap; gap: 5px; margin-bottom: 10px; }
  .flow-func-chip {
    font-family: Consolas, "Cascadia Code", monospace; font-size: 11.5px; padding: 4px 8px;
    border-radius: 6px; cursor: pointer; background: var(--card); border: 1px solid var(--border); color: var(--text);
    transition: background 0.15s, border-color 0.15s;
  }
  .flow-func-chip:hover { border-color: var(--cyan); }
  .flow-func-chip.active { background: var(--cyan); color: #06131f; font-weight: bold; border-color: var(--cyan); }
  .flow-step-list { list-style: none; margin: 0; padding: 0; display: flex; flex-direction: column; gap: 6px; }
  .flow-step {
    background: #0e1624; border: 1px solid var(--border); border-radius: 7px; padding: 7px 10px;
    transition: border-color 0.15s, background 0.15s;
  }
  .flow-step.self { border-left: 3px solid var(--cyan); }
  .flow-step.external { border-left: 3px solid var(--green); }
  .flow-step-head { display: flex; align-items: center; gap: 8px; cursor: pointer; }
  .flow-step:hover { background: #142034; }
  .flow-num {
    min-width: 22px; height: 22px; border-radius: 999px; font-size: 11px; font-weight: bold;
    display: inline-flex; align-items: center; justify-content: center; flex-shrink: 0;
    background: #1e293b; color: var(--cyan); border: 1px solid var(--border);
  }
  .flow-step.external .flow-num { background: rgba(16,185,129,0.2); color: #6ee7b7; border-color: #10b981; }
  .flow-expr { font-family: Consolas, "Cascadia Code", monospace; font-size: 12px; color: #e2e8f0; flex: 1; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
  .flow-tag {
    font-size: 10.5px; padding: 1px 6px; border-radius: 4px; flex-shrink: 0;
    background: #19263a; color: var(--muted); border: 1px solid var(--border);
  }
  .flow-step.external .flow-tag { color: #a7f3d0; border-color: rgba(52,211,153,0.45); }
  .flow-nested-wrap {
    display: grid; grid-template-rows: 0fr; opacity: 0;
    transition: grid-template-rows 0.24s cubic-bezier(0.22, 1, 0.36, 1), opacity 0.18s ease;
  }
  .flow-step.open > .flow-nested-wrap { grid-template-rows: 1fr; opacity: 1; }
  .flow-nested-inner { overflow: hidden; min-height: 0; }
  .flow-nested { margin: 8px 0 2px 14px; padding-left: 10px; border-left: 1px dashed #334155; display: flex; flex-direction: column; gap: 5px; }
  .code-line.highlight-line { background: rgba(56, 189, 248, 0.22); border-radius: 3px; }
  .code-viewer {
    flex: 1; background: #080d16; padding: 12px 14px; overflow: auto;
    font-family: Consolas, "Cascadia Code", monospace; font-size: 12.5px; line-height: 1.55;
    white-space: pre; color: #e2e8f0; tab-size: 4;
  }
  .code-line { display: flex; }
  .code-ln {
    width: 42px; flex-shrink: 0; color: #475569; text-align: right;
    padding-right: 12px; user-select: none; border-right: 1px solid #1e293b; margin-right: 12px;
  }
  .tok-kw { color: #c084fc; }
  .tok-cmt { color: #64748b; font-style: italic; }
  .tok-str { color: #86efac; }
  .tok-pp { color: #fb923c; }
  .list-area { flex: 1; overflow: auto; padding: 18px; display: none; }
  .tree-root { background: var(--panel); border: 1px solid var(--border); border-radius: 10px; padding: 12px 14px; margin-bottom: 12px; }
  .tree-node { margin-left: 20px; border-left: 1px dashed var(--border); padding-left: 12px; margin-top: 6px; }
  .tree-item { display: inline-flex; align-items: center; gap: 8px; padding: 4px 10px; border-radius: 6px; background: var(--card); border: 1px solid var(--border); cursor: pointer; font-size: 13px; }
  .tree-item:hover { border-color: var(--cyan); }
  table { width: 100%; border-collapse: collapse; font-size: 12.5px; background: var(--panel); }
  th, td { padding: 7px 11px; border-bottom: 1px solid var(--border); text-align: left; }
  th { background: #182334; color: var(--muted); }
  tr:hover td { background: #1b2a42; cursor: pointer; }

  /* Fullscreen Code Modal */
  #codeModal {
    position: fixed; inset: 0; background: rgba(5,10,18,0.82); display: none;
    align-items: center; justify-content: center; z-index: 100; padding: 28px;
  }
  #codeModal .modal-inner {
    width: min(1000px, 95vw); height: min(85vh, 820px); background: var(--panel);
    border: 1px solid var(--cyan); border-radius: 10px; display: flex; flex-direction: column; overflow: hidden;
  }
  #codeModal .modal-head {
    padding: 10px 16px; background: #162235; border-bottom: 1px solid var(--border);
    display: flex; justify-content: space-between; align-items: center;
  }
  #codeModal pre {
    flex: 1; margin: 0; padding: 14px 18px; overflow: auto; background: #090e17;
    font-family: Consolas, "Cascadia Code", monospace; font-size: 12.5px; line-height: 1.5; color: #e2e8f0;
  }
</style>
</head>
<body>
<header>
  <h1>KohakuEngine Blueprint Class Map</h1>
  <span class="pill" id="statModules"></span>
  <span class="pill" id="statClasses"></span>
  <span class="pill" id="statEdges"></span>
  <span class="pill" id="statCycles"></span>
  <div class="tabs">
    <button class="btn active" data-tab="blueprint">ブループリント図</button>
    <button class="btn" data-tab="inheritance">クラス継承ツリー</button>
    <button class="btn" data-tab="ranking">結合度・行数</button>
  </div>
</header>

<div class="toolbar">
  <input id="searchInput" type="text" placeholder="クラス名・ファイル名で検索..." />
  <select id="layerFilter"><option value="">すべてのレイヤー</option></select>
  <select id="layoutMode" title="ノードの並べ替え基準を変更">
    <option value="cluster" selected>並替: 視認性重視 (クラスタ枠・2段)</option>
    <option value="star">並替: 選択ノード中心 (依存元←中央→依存先)</option>
    <option value="role">並替: 用途・役割別</option>
    <option value="layer">並替: レイヤー別</option>
    <option value="dependency">並替: 依存フロー順 (上位→基盤)</option>
    <option value="inheritance">並替: 継承ファミリー別</option>
    <option value="coupling">並替: 結合度が高い順</option>
    <option value="lines">並替: コード行数が多い順</option>
  </select>
  <button class="btn" id="focusBtn">選択周辺のみ表示: OFF</button>
  <button class="btn" id="fitBtn">全体表示</button>
  <button class="btn" id="clearBtn">選択解除</button>
  <div class="legend">
    <span><span class="dot" style="background:var(--cyan)"></span>依存先 (include)</span>
    <span><span class="dot" style="background:var(--orange)"></span>依存元</span>
    <span><span class="dot" style="background:var(--gold)"></span>継承</span>
    <span style="color:#64748b">背景クリック:解除 / ホイール:ズーム / ドラッグ:移動</span>
  </div>
</div>

<main>
  <div id="bpContainer">
    <div id="bpWorld">
      <div id="bpGroups"></div>
      <svg id="bpWires" width="1" height="1"></svg>
      <div id="bpNodes"></div>
    </div>
  </div>
  <div id="listArea" class="list-area"></div>
  <div id="resizer" title="ドラッグで右パネルの幅を自由に変更"></div>
  <aside class="sidebar" id="sidebar"></aside>
</main>

<div id="codeModal">
  <div class="modal-inner">
    <div class="modal-head">
      <b id="modalTitle" style="color:var(--cyan)"></b>
      <button class="btn" id="closeModalBtn">閉じる (ESC)</button>
    </div>
    <pre id="modalCode"></pre>
  </div>
</div>

<script>
const DATA = __DATA_JSON__;
const LOCAL_NOTES_KEY = "kohaku_class_notes_override_v1";
const userNotes = (() => {
  const base = Object.assign({}, DATA.classNotes || {});
  try {
    const saved = JSON.parse(localStorage.getItem(LOCAL_NOTES_KEY) || "{}");
    if (saved && typeof saved === "object") Object.assign(base, saved);
  } catch {}
  return base;
})();
for (const m of DATA.modules) {
  if (userNotes[m.name]) {
    m.summary = userNotes[m.name];
    m.summarySource = "manual";
  }
}
let editingNoteModId = null;

function downloadClassNotesJson() {
  const out = {
    _guide: "クラス名（またはモジュール名）ごとに日本語の説明を書くと、ArchitectureMap上でソースコメントより優先して表示されます。",
    ...userNotes,
  };
  const blob = new Blob([JSON.stringify(out, null, 2) + "\n"], { type: "application/json;charset=utf-8" });
  const a = document.createElement("a");
  a.href = URL.createObjectURL(blob);
  a.download = "ClassNotes.json";
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 1000);
}
const modById = Object.fromEntries(DATA.modules.map(m => [m.id, m]));
const clsByName = Object.fromEntries(DATA.classes.map(c => [c.name, c]));
const layers = [...new Set(DATA.modules.map(m => m.layer))].sort();

const LAYER_COLORS = {
  "Scene/Application": "#6d28d9",
  "Scene/Gameplay": "#7c3aed",
  "Scene/Title": "#8b5cf6",
  "Scene/Result": "#9333ea",
  "Scene/Loading": "#a855f7",
  "Scene/Common": "#5b21b6",
  "Scene/Test": "#475569",
  "Player": "#0284c7",
  "Enemy": "#dc2626",
  "Boss": "#be185d",
  "Gimmick": "#ca8a04",
  "Stage": "#0d9488",
  "UI": "#2563eb",
  "Camera": "#0891b2",
  "Collision": "#ea580c",
  "Tutorial": "#4f46e5",
  "Config": "#15803d",
  "Common": "#334155",
};

const LAYER_ORDER = [
  "Scene/Application", "Scene/Title", "Scene/Gameplay", "Scene/Loading", "Scene/Result", "Scene/Common",
  "Player", "Enemy", "Boss", "Gimmick", "Stage", "UI", "Camera", "Collision", "Tutorial",
  "Config", "Common", "Scene/Test"
];

document.getElementById("statModules").textContent = `モジュール: ${DATA.stats.totalModules}`;
document.getElementById("statClasses").textContent = `クラス: ${DATA.stats.totalClasses}`;
document.getElementById("statEdges").textContent = `ワイヤー: ${DATA.stats.totalEdges}`;
const cycEl = document.getElementById("statCycles");
cycEl.textContent = `循環依存: ${DATA.stats.directCycles}`;
cycEl.classList.add(DATA.stats.directCycles > 0 ? "warn" : "ok");

const layerSelect = document.getElementById("layerFilter");
for (const l of layers) {
  const opt = document.createElement("option");
  opt.value = l; opt.textContent = l;
  layerSelect.appendChild(opt);
}

let activeTab = "blueprint";
let sidebarTab = "overview"; // overview | header | cpp
let sidebarWideMode = false;
let selectedId = null;
const expandedFuncKeys = new Set();
let activeFlowFuncName = null;
const expandedFlowSteps = new Set();
let jumpToHeaderLine = null;
let searchTerm = "";
let layerFilter = "";
let layoutMode = "cluster";
let focusNeighborsOnly = false;

// Viewport state
let panX = 36, panY = 36, zoom = 0.72;
const nodePositions = {};
const nodeElements = {};
let groupLabels = [];
let groupBoxes = [];

function getRoleGroup(m) {
  const l = m.layer || "";
  if (l.startsWith("Scene/")) return "シーン進行";
  if (l === "Player" || l === "Camera") return "プレイヤー・カメラ";
  if (l === "Enemy" || l === "Boss") return "敵・ボス・AI";
  if (l === "Stage" || l === "Gimmick" || l === "Collision") return "ステージ・ギミック・判定";
  if (l === "UI" || l === "Tutorial") return "UI・HUD・チュートリアル";
  if (l === "Config") return "設定・JSONローダ";
  return "共通・ユーティリティ";
}

const ROLE_ORDER = [
  "シーン進行",
  "プレイヤー・カメラ",
  "敵・ボス・AI",
  "ステージ・ギミック・判定",
  "UI・HUD・チュートリアル",
  "設定・JSONローダ",
  "共通・ユーティリティ",
];

// Place grouped columns cleanly and record header labels
function placeColumns(groups, maxPerCol = 14) {
  const colXGap = 286;
  const rowYGap = 114;
  const topOffset = 58;
  let colIndex = 0;
  groupLabels = [];

  for (const g of groups) {
    if (!g.mods || g.mods.length === 0) continue;
    const startCol = colIndex;
    groupLabels.push({
      x: startCol * colXGap + 40,
      y: 12,
      text: `${g.title} (${g.mods.length})`,
      color: g.color || "#38bdf8",
    });
    g.mods.forEach((m, idx) => {
      const subCol = Math.floor(idx / maxPerCol);
      const row = idx % maxPerCol;
      nodePositions[m.id] = {
        x: (startCol + subCol) * colXGap + 40,
        y: row * rowYGap + topOffset,
      };
    });
    colIndex += Math.ceil(g.mods.length / maxPerCol);
  }
}

function computeLayout(mode = layoutMode) {
  layoutMode = mode;
  groupLabels = [];
  groupBoxes = [];

  if (mode === "cluster") {
    // 視認性最優先: 役割別ブループリント・コメント枠を上下2段の16:9ワイド配置にまとめる
    const roleColors = {
      "シーン進行": "#7c3aed",
      "プレイヤー・カメラ": "#0284c7",
      "敵・ボス・AI": "#dc2626",
      "ステージ・ギミック・判定": "#0d9488",
      "UI・HUD・チュートリアル": "#2563eb",
      "設定・JSONローダ": "#15803d",
      "共通・ユーティリティ": "#64748b",
    };
    const rows = [
      ["シーン進行", "プレイヤー・カメラ", "敵・ボス・AI"],
      ["ステージ・ギミック・判定", "UI・HUD・チュートリアル", "設定・JSONローダ", "共通・ユーティリティ"],
    ];
    const nodeW = 224, gapX = 24, gapY = 18, nodeH = 98;
    const padX = 22, padTop = 52, padBottom = 22, boxGapX = 48, boxGapY = 56;
    let curY = 30;

    for (const rowRoles of rows) {
      let curX = 30;
      let rowMaxH = 0;
      for (const role of rowRoles) {
        const mods = DATA.modules
          .filter(m => getRoleGroup(m) === role)
          .sort((a, b) => (b.usedBy.length + b.deps.length) - (a.usedBy.length + a.deps.length) || a.name.localeCompare(b.name));
        if (mods.length === 0) continue;
        // Pick balanced columns per cluster so boxes are compact & readable
        const cols = mods.length <= 6 ? 2 : (mods.length <= 18 ? 3 : 4);
        const rCount = Math.ceil(mods.length / cols);
        const boxW = padX * 2 + cols * nodeW + (cols - 1) * gapX;
        const boxH = padTop + padBottom + rCount * nodeH + Math.max(0, rCount - 1) * gapY;

        groupBoxes.push({
          x: curX, y: curY, w: boxW, h: boxH,
          title: role, count: mods.length,
          color: roleColors[role] || "#38bdf8",
        });

        mods.forEach((m, idx) => {
          const c = idx % cols;
          const r = Math.floor(idx / cols);
          nodePositions[m.id] = {
            x: curX + padX + c * (nodeW + gapX),
            y: curY + padTop + r * (nodeH + gapY),
          };
        });
        curX += boxW + boxGapX;
        rowMaxH = Math.max(rowMaxH, boxH);
      }
      curY += rowMaxH + boxGapY;
    }
    return;
  }

  if (mode === "star") {
    // 選択ノード（未選択なら最大ハブ）を中央に置き、左に依存元・右に依存先を対称配置
    let center = selectedId ? modById[selectedId] : null;
    if (!center) {
      center = [...DATA.modules].sort((a, b) => (b.usedBy.length + b.deps.length) - (a.usedBy.length + a.deps.length))[0];
    }
    if (!center) return;
    const inMods = center.usedBy.map(id => modById[id]).filter(Boolean);
    const outMods = center.deps.map(id => modById[id]).filter(Boolean);
    const relSet = new Set([center.id, ...center.usedBy, ...center.deps]);
    const otherMods = DATA.modules.filter(m => !relSet.has(m.id));

    const rowH = 112;
    const maxSide = Math.max(inMods.length, outMods.length, 1);
    const sideHeight = maxSide * rowH;
    const baseY = 70;

    groupLabels.push(
      { x: 40, y: 18, text: `← 依存元 / 呼び出し元 (${inMods.length})`, color: "#fb923c" },
      { x: 430, y: 18, text: `中心ノード: ${center.name}`, color: "#ffffff" },
      { x: 820, y: 18, text: `→ 依存先 / include先 (${outMods.length})`, color: "#38bdf8" }
    );

    const inStartY = baseY + Math.max(0, (sideHeight - inMods.length * rowH) * 0.5);
    inMods.forEach((m, i) => {
      const col = Math.floor(i / 10);
      const row = i % 10;
      nodePositions[m.id] = { x: 40 - col * 255, y: inStartY + row * rowH };
    });

    nodePositions[center.id] = { x: 430, y: baseY + Math.max(0, (Math.min(maxSide, 10) * rowH - rowH) * 0.5) };

    const outStartY = baseY + Math.max(0, (sideHeight - outMods.length * rowH) * 0.5);
    outMods.forEach((m, i) => {
      const col = Math.floor(i / 10);
      const row = i % 10;
      nodePositions[m.id] = { x: 820 + col * 255, y: outStartY + row * rowH };
    });

    const otherStartY = baseY + Math.min(maxSide, 10) * rowH + 90;
    if (otherMods.length > 0) {
      groupLabels.push({ x: 40, y: otherStartY - 42, text: `その他のモジュール (${otherMods.length})`, color: "#64748b" });
      otherMods.forEach((m, idx) => {
        const c = idx % 8;
        const r = Math.floor(idx / 8);
        nodePositions[m.id] = { x: 40 + c * 250, y: otherStartY + r * rowH };
      });
    }
    return;
  }

  if (mode === "layer") {
    const colOrder = [...new Set([...LAYER_ORDER, ...layers])];
    const groups = colOrder.map(layer => ({
      title: layer,
      color: LAYER_COLORS[layer] || "#38bdf8",
      mods: DATA.modules.filter(m => m.layer === layer).sort((a, b) => a.name.localeCompare(b.name)),
    }));
    placeColumns(groups, 14);
    return;
  }

  if (mode === "role") {
    const roleColors = {
      "シーン進行": "#7c3aed",
      "プレイヤー・カメラ": "#0284c7",
      "敵・ボス・AI": "#dc2626",
      "ステージ・ギミック・判定": "#0d9488",
      "UI・HUD・チュートリアル": "#2563eb",
      "設定・JSONローダ": "#15803d",
      "共通・ユーティリティ": "#64748b",
    };
    const groups = ROLE_ORDER.map(role => ({
      title: role,
      color: roleColors[role] || "#38bdf8",
      mods: DATA.modules
        .filter(m => getRoleGroup(m) === role)
        .sort((a, b) => (b.usedBy.length + b.deps.length) - (a.usedBy.length + a.deps.length)),
    }));
    placeColumns(groups, 12);
    return;
  }

  if (mode === "dependency") {
    // Topological tiering: high-level entrypoints (few incoming) on left -> shared foundations (many incoming) on right
    const tierMap = new Map();
    const visiting = new Set();
    function getDepth(id) {
      if (tierMap.has(id)) return tierMap.get(id);
      if (visiting.has(id)) return 0; // cycle guard
      visiting.add(id);
      const m = modById[id];
      let d = 0;
      if (m && m.usedBy.length > 0) {
        let maxParent = 0;
        for (const u of m.usedBy) {
          if (u !== id) maxParent = Math.max(maxParent, getDepth(u) + 1);
        }
        d = Math.min(maxParent, 7);
      }
      visiting.delete(id);
      tierMap.set(id, d);
      return d;
    }
    for (const m of DATA.modules) getDepth(m.id);
    const tierNames = [
      "Tier 0: エントリ・上位",
      "Tier 1: シーン制御",
      "Tier 2: ゲーム機能",
      "Tier 3: サブシステム",
      "Tier 4: 部品・モデル",
      "Tier 5: 共通データ",
      "Tier 6: 基盤",
      "Tier 7+: 最深基盤",
    ];
    const groups = [];
    for (let t = 0; t <= 7; t++) {
      const mods = DATA.modules
        .filter(m => tierMap.get(m.id) === t)
        .sort((a, b) => b.usedBy.length - a.usedBy.length);
      if (mods.length > 0) {
        groups.push({ title: tierNames[t], color: t === 0 ? "#8b5cf6" : (t >= 5 ? "#15803d" : "#0284c7"), mods });
      }
    }
    placeColumns(groups, 14);
    return;
  }

  if (mode === "inheritance") {
    // Group by inheritance root class, then standalone modules
    const assigned = new Set();
    const groups = [];
    const roots = DATA.classes
      .filter(c => !c.bases.some(b => clsByName[b]) && c.children.length > 0)
      .sort((a, b) => b.children.length - a.children.length);

    function collectFamilyModIds(cls, outArr) {
      const mid = cls.header ? cls.header.replace(/\.h$/, "") : "";
      if (mid && modById[mid] && !assigned.has(mid)) {
        assigned.add(mid);
        outArr.push(modById[mid]);
      }
      for (const cn of cls.children) {
        if (clsByName[cn]) collectFamilyModIds(clsByName[cn], outArr);
      }
    }
    for (const r of roots) {
      const fam = [];
      collectFamilyModIds(r, fam);
      if (fam.length > 0) {
        groups.push({ title: `${r.name} 系`, color: "#facc15", mods: fam });
      }
    }
    const rest = DATA.modules
      .filter(m => !assigned.has(m.id))
      .sort((a, b) => a.layer.localeCompare(b.layer) || a.name.localeCompare(b.name));
    if (rest.length > 0) {
      groups.push({ title: "単独クラス / 非継承", color: "#64748b", mods: rest });
    }
    placeColumns(groups, 12);
    return;
  }

  if (mode === "coupling" || mode === "lines") {
    const sorted = [...DATA.modules].sort((a, b) => {
      if (mode === "coupling") {
        return (b.usedBy.length + b.deps.length) - (a.usedBy.length + a.deps.length) || b.lines - a.lines;
      }
      return b.lines - a.lines;
    });
    const cols = 8;
    const colXGap = 276;
    const rowYGap = 114;
    groupLabels = [{
      x: 40, y: 12,
      text: mode === "coupling" ? "結合度が高い順（左上ほど中心ハブ）" : "コード行数が多い順（左上ほど大規模）",
      color: mode === "coupling" ? "#fb923c" : "#38bdf8",
    }];
    sorted.forEach((m, idx) => {
      const col = idx % cols;
      const row = Math.floor(idx / cols);
      nodePositions[m.id] = { x: col * colXGap + 40, y: row * rowYGap + 58 };
    });
  }
}
computeLayout("cluster");

function getVisibleModules() {
  const sel = selectedId ? modById[selectedId] : null;
  const relSet = sel ? new Set([sel.id, ...sel.deps, ...sel.usedBy]) : null;
  return DATA.modules.filter(m => {
    if (layerFilter && m.layer !== layerFilter) return false;
    if (focusNeighborsOnly && relSet && !relSet.has(m.id)) return false;
    if (searchTerm) {
      const q = searchTerm;
      const match = m.name.toLowerCase().includes(q)
        || (m.summary && m.summary.toLowerCase().includes(q))
        || m.classes.some(c => c.toLowerCase().includes(q))
        || m.publicFuncs.some(f => f.sig.toLowerCase().includes(q) || (f.comment && f.comment.toLowerCase().includes(q)));
      if (!match) return false;
    }
    return true;
  });
}

function updateTransform() {
  document.getElementById("bpWorld").style.transform = `translate(${panX}px, ${panY}px) scale(${zoom})`;
}

function renderWires(visibleIds) {
  const svg = document.getElementById("bpWires");
  const sel = selectedId ? modById[selectedId] : null;
  let paths = "";
  const nodeW = 224;

  for (const e of DATA.edges) {
    if (!visibleIds.has(e.from) || !visibleIds.has(e.to)) continue;
    const a = nodePositions[e.from];
    const b = nodePositions[e.to];
    if (!a || !b) continue;

    const isOut = sel && e.from === sel.id;
    const isIn = sel && e.to === sel.id;
    // When nothing is selected, only draw faint wires to keep readability crisp; when selected, glow connected wires!
    if (sel && !isOut && !isIn) continue;

    const x1 = a.x + nodeW;
    const y1 = a.y + 44;
    const x2 = b.x;
    const y2 = b.y + 44;
    const dx = Math.max(60, Math.abs(x2 - x1) * 0.45);
    const d = `M ${x1} ${y1} C ${x1 + dx} ${y1}, ${x2 - dx} ${y2}, ${x2} ${y2}`;

    let stroke = "rgba(148, 163, 184, 0.14)";
    let width = 1.3;
    if (e.kind === "inherit") {
      stroke = sel ? "#facc15" : "rgba(250, 204, 21, 0.32)";
      width = sel ? 2.8 : 1.7;
    } else if (isOut) {
      stroke = "#38bdf8";
      width = 2.6;
    } else if (isIn) {
      stroke = "#fb923c";
      width = 2.6;
    }
    paths += `<path d="${d}" fill="none" stroke="${stroke}" stroke-width="${width}" />`;
  }
  svg.innerHTML = paths;
}

let activeNodeDrag = null;
let nodesInitialized = false;
let layoutAnimRaf = null;
let cameraAnimRaf = null;

function easeOutCubic(t) { return 1 - Math.pow(1 - t, 3); }
function easeOutQuart(t) { return 1 - Math.pow(1 - t, 4); }

function cancelCameraAnim() {
  if (cameraAnimRaf) {
    cancelAnimationFrame(cameraAnimRaf);
    cameraAnimRaf = null;
  }
}

function animateCameraTo(targetPanX, targetPanY, targetZoom, durationMs = 340) {
  cancelCameraAnim();
  const startPanX = panX, startPanY = panY, startZoom = zoom;
  const startTime = performance.now();
  function step(now) {
    const t = Math.min(1, (now - startTime) / durationMs);
    const e = easeOutCubic(t);
    panX = startPanX + (targetPanX - startPanX) * e;
    panY = startPanY + (targetPanY - startPanY) * e;
    zoom = startZoom + (targetZoom - startZoom) * e;
    updateTransform();
    if (t < 1) {
      cameraAnimRaf = requestAnimationFrame(step);
    } else {
      cameraAnimRaf = null;
    }
  }
  cameraAnimRaf = requestAnimationFrame(step);
}

function animateLayoutTo(mode, fitAfter = true) {
  if (layoutAnimRaf) {
    cancelAnimationFrame(layoutAnimRaf);
    layoutAnimRaf = null;
  }
  const fromPos = {};
  for (const m of DATA.modules) {
    const p = nodePositions[m.id] || { x: 40, y: 40 };
    fromPos[m.id] = { x: p.x, y: p.y };
  }
  computeLayout(mode);
  const toPos = {};
  for (const m of DATA.modules) {
    const p = nodePositions[m.id] || { x: 40, y: 40 };
    toPos[m.id] = { x: p.x, y: p.y };
  }

  // Compute camera target from final layout before starting interpolation
  let camTarget = null;
  if (fitAfter) camTarget = computeFitCamera(toPos);

  renderBlueprint(true);
  if (camTarget) animateCameraTo(camTarget.panX, camTarget.panY, camTarget.zoom, 420);

  const visibleIds = new Set(getVisibleModules().map(m => m.id));
  const durationMs = 420;
  const startTime = performance.now();
  function step(now) {
    const t = Math.min(1, (now - startTime) / durationMs);
    const e = easeOutQuart(t);
    for (const m of DATA.modules) {
      const a = fromPos[m.id];
      const b = toPos[m.id];
      const x = a.x + (b.x - a.x) * e;
      const y = a.y + (b.y - a.y) * e;
      nodePositions[m.id] = { x, y };
      const el = nodeElements[m.id];
      if (el) {
        el.style.left = x + "px";
        el.style.top = y + "px";
      }
    }
    renderWires(visibleIds);
    if (t < 1) {
      layoutAnimRaf = requestAnimationFrame(step);
    } else {
      layoutAnimRaf = null;
    }
  }
  layoutAnimRaf = requestAnimationFrame(step);
}

function ensureNodeElements() {
  if (nodesInitialized) return;
  nodesInitialized = true;
  const nodesRoot = document.getElementById("bpNodes");
  nodesRoot.innerHTML = "";
  for (const m of DATA.modules) {
    const el = document.createElement("div");
    el.className = "bp-node";
    if (m.summary) el.title = `${m.name}\n${m.summary}`;
    const headColor = LAYER_COLORS[m.layer] || "#334155";
    const funcPreview = m.publicFuncs.slice(0, 2).map(f => `<div>ƒ ${escapeHtml(f.sig)}</div>`).join("");
    el.innerHTML = `
      <div class="bp-head" style="background:linear-gradient(90deg, ${headColor}, #1e293b)">
        <span style="overflow:hidden;text-overflow:ellipsis;white-space:nowrap">${escapeHtml(m.name)}</span>
        <span class="layer-tag">${escapeHtml(m.layer.replace("Scene/",""))}</span>
      </div>
      <div class="bp-order-badge"></div>
      <div class="bp-body">
        <span class="pin-row"><span class="pin in"></span>${m.usedBy.length}</span>
        <span>${m.lines}L</span>
        <span class="pin-row">${m.deps.length}<span class="pin out"></span></span>
      </div>
      ${funcPreview ? `<div class="bp-funcs">${funcPreview}</div>` : ""}
    `;
    el.addEventListener("mousedown", ev => {
      ev.stopPropagation();
      cancelCameraAnim();
      const pos = nodePositions[m.id] || { x: 40, y: 40 };
      el.classList.add("dragging");
      activeNodeDrag = {
        id: m.id, el, pos,
        visibleIds: new Set(getVisibleModules().map(x => x.id)),
        moved: false, startX: ev.clientX, startY: ev.clientY,
        origX: pos.x, origY: pos.y,
      };
    });
    el.addEventListener("dblclick", ev => {
      ev.stopPropagation();
      openCodeModal(m);
    });
    nodesRoot.appendChild(el);
    nodeElements[m.id] = el;
  }
}

function getActiveFlowOrderMap() {
  const map = new Map();
  if (sidebarTab !== "flow" || !selectedId || !modById[selectedId]) return map;
  const m = modById[selectedId];
  const flows = m.callFlows || [];
  const fn = flows.find(f => f.name === activeFlowFuncName) || flows[0];
  if (!fn) return map;
  let order = 1;
  for (const c of fn.calls || []) {
    if (c.kind === "external" && c.targetModId && c.targetModId !== m.id) {
      if (!map.has(c.targetModId)) map.set(c.targetModId, order);
    }
    order++;
  }
  return map;
}

function renderBlueprint(skipPositionWrite = false) {
  ensureNodeElements();
  const groupsRoot = document.getElementById("bpGroups");
  groupsRoot.innerHTML = "";
  const visible = getVisibleModules();
  const visibleIds = new Set(visible.map(m => m.id));
  const sel = selectedId ? modById[selectedId] : null;
  const depSet = new Set(sel ? sel.deps : []);
  const usedSet = new Set(sel ? sel.usedBy : []);
  const flowOrderMap = getActiveFlowOrderMap();
  const isFlowHighlight = flowOrderMap.size > 0;

  // Draw Blueprint Comment Boxes & group headers
  if (!layerFilter && !searchTerm && !focusNeighborsOnly) {
    for (const gb of groupBoxes) {
      const box = document.createElement("div");
      box.className = "bp-group-box";
      box.style.left = gb.x + "px";
      box.style.top = gb.y + "px";
      box.style.width = gb.w + "px";
      box.style.height = gb.h + "px";
      box.style.borderColor = gb.color + "88";
      box.innerHTML = `<div class="bp-group-box-title" style="background:linear-gradient(90deg, ${gb.color}55, rgba(15,23,42,0.5))"><span>${escapeHtml(gb.title)}</span><span style="font-size:11.5px;opacity:0.85">${gb.count} モジュール</span></div>`;
      groupsRoot.appendChild(box);
    }
    for (const gl of groupLabels) {
      const lbl = document.createElement("div");
      lbl.className = "bp-group-label";
      lbl.style.left = gl.x + "px";
      lbl.style.top = gl.y + "px";
      lbl.style.borderLeftColor = gl.color;
      lbl.textContent = gl.text;
      groupsRoot.appendChild(lbl);
    }
  }

  for (const m of DATA.modules) {
    const el = nodeElements[m.id];
    if (!el) continue;
    if (!visibleIds.has(m.id)) {
      el.style.display = "none";
      continue;
    }
    el.style.display = "";
    const flowNum = flowOrderMap.get(m.id);
    const badge = el.querySelector(".bp-order-badge");
    if (badge) badge.textContent = flowNum ? `#${flowNum}` : "";
    el.classList.toggle("selected", Boolean(sel && m.id === sel.id));
    el.classList.toggle("flow-target", Boolean(flowNum));
    if (isFlowHighlight) {
      el.classList.toggle("rel-out", false);
      el.classList.toggle("rel-in", false);
      el.classList.toggle("dimmed", Boolean(sel && m.id !== sel.id && !flowNum));
    } else {
      el.classList.toggle("rel-out", Boolean(sel && m.id !== sel.id && depSet.has(m.id)));
      el.classList.toggle("rel-in", Boolean(sel && m.id !== sel.id && usedSet.has(m.id)));
      el.classList.toggle("dimmed", Boolean(sel && m.id !== sel.id && !depSet.has(m.id) && !usedSet.has(m.id)));
    }

    if (!skipPositionWrite) {
      const pos = nodePositions[m.id] || { x: 40, y: 40 };
      el.style.left = pos.x + "px";
      el.style.top = pos.y + "px";
    }
  }

  renderWires(visibleIds);
  updateTransform();
}

window.addEventListener("mousemove", ev => {
  if (!activeNodeDrag) return;
  const d = activeNodeDrag;
  const dx = (ev.clientX - d.startX) / zoom;
  const dy = (ev.clientY - d.startY) / zoom;
  if (Math.abs(ev.clientX - d.startX) > 4 || Math.abs(ev.clientY - d.startY) > 4) d.moved = true;
  d.pos.x = d.origX + dx;
  d.pos.y = d.origY + dy;
  nodePositions[d.id] = d.pos;
  d.el.style.left = d.pos.x + "px";
  d.el.style.top = d.pos.y + "px";
  renderWires(d.visibleIds);
});
window.addEventListener("mouseup", () => {
  if (!activeNodeDrag) return;
  const d = activeNodeDrag;
  activeNodeDrag = null;
  d.el.classList.remove("dragging");
  if (!d.moved) selectModule(d.id);
});

function escapeHtml(s) {
  return String(s).replace(/&/g,"&amp;").replace(/</g,"&lt;").replace(/>/g,"&gt;");
}

function selectModule(id, centerOnNode = false, preserveFlowFunc = false) {
  const prevId = selectedId;
  selectedId = (selectedId === id && !centerOnNode) ? null : id;
  if (selectedId !== prevId) {
    expandedFuncKeys.clear();
    expandedFlowSteps.clear();
    if (!preserveFlowFunc) activeFlowFuncName = null;
    jumpToHeaderLine = null;
    editingNoteModId = null;
  }
  if (layoutMode === "star" && selectedId) {
    animateLayoutTo("star", true);
    renderSidebar();
    return;
  }
  render();
  renderSidebar();
  if (centerOnNode && selectedId && nodePositions[selectedId] && activeTab === "blueprint") {
    const c = document.getElementById("bpContainer");
    const p = nodePositions[selectedId];
    const targetZoom = Math.max(zoom, 0.85);
    const targetX = c.clientWidth * 0.5 - (p.x + 112) * targetZoom;
    const targetY = c.clientHeight * 0.5 - (p.y + 45) * targetZoom;
    animateCameraTo(targetX, targetY, targetZoom, 340);
  }
}

function highlightCppLine(raw) {
  let s = escapeHtml(raw);
  // Comment at end of line
  const cmtIdx = s.indexOf("//");
  let cmt = "";
  if (cmtIdx >= 0) {
    cmt = `<span class="tok-cmt">${s.slice(cmtIdx)}</span>`;
    s = s.slice(0, cmtIdx);
  }
  s = s.replace(/(&quot;[^&]*?&quot;|"[^"]*?")/g, '<span class="tok-str">$1</span>');
  if (/^\s*#/.test(s)) {
    return `<span class="tok-pp">${s}</span>${cmt}`;
  }
  s = s.replace(/\b(class|struct|enum|public|private|protected|virtual|override|final|const|constexpr|static|inline|void|bool|int|float|double|size_t|uint32_t|int32_t|return|if|else|for|while|switch|case|namespace|using|auto|nullptr|true|false)\b/g, '<span class="tok-kw">$1</span>');
  return s + cmt;
}

function renderCodeHtml(sourceText, highlightLine = null) {
  if (!sourceText) return `<div class="meta" style="padding:16px">コードがありません</div>`;
  const lines = sourceText.split("\n");
  return lines.map((line, i) => {
    const ln = i + 1;
    const cls = (highlightLine === ln) ? "code-line highlight-line" : "code-line";
    return `<div class="${cls}" data-ln="${ln}"><span class="code-ln">${ln}</span><span>${highlightCppLine(line)}</span></div>`;
  }).join("");
}

function openCodeModal(m) {
  if (!m) return;
  const src = (sidebarTab === "cpp" && m.cppPreview) ? m.cppPreview : (m.sourcePreview || m.cppPreview);
  if (!src) return;
  const title = (sidebarTab === "cpp" && m.cpp) ? `${m.cpp}（先頭350行）` : `${m.header || m.name}（先頭400行）`;
  document.getElementById("modalTitle").textContent = title;
  document.getElementById("modalCode").innerHTML = renderCodeHtml(src);
  document.getElementById("codeModal").style.display = "flex";
}

let lastSidebarRenderKey = "";

function renderSidebar(anchorFuncKey = null, anchorViewportTop = null) {
  const sb = document.getElementById("sidebar");
  const prevBody = sb.querySelector(".sb-body");
  const prevScrollTop = prevBody ? prevBody.scrollTop : 0;
  const prevCode = sb.querySelector("#sbCodeViewer");
  const prevCodeScrollTop = prevCode ? prevCode.scrollTop : 0;
  const renderKey = `${selectedId || ""}|${sidebarTab}`;
  const keepScroll = (renderKey === lastSidebarRenderKey);
  lastSidebarRenderKey = renderKey;

  if (!selectedId || !modById[selectedId]) {
    let body = `<div class="meta" style="line-height:1.7">
      ブループリント上のノードをクリックすると、そのクラスの <b>関数一覧・メンバ変数・ヘッダ(.h)・実装(.cpp)</b> を右パネルで広く覗き見できます。<br/>
      左の境界線 <b>(⋮)</b> をドラッグするとパネル幅を自由に広げられます。
    </div>`;
    if (DATA.cycles.length > 0) {
      body += `<h3>相互循環依存 (${DATA.cycles.length})</h3><div class="chip-list">`;
      for (const [a, b] of DATA.cycles) body += `<span class="chip" style="border-color:var(--danger)">${escapeHtml(a)} ↔ ${escapeHtml(b)}</span>`;
      body += `</div>`;
    }
    sb.innerHTML = `<div class="sb-top"><div class="sb-title-row"><h2>ノードをクリックして覗く</h2></div></div><div class="sb-body">${body}</div>`;
    return;
  }

  const m = modById[selectedId];
  const hasH = Boolean(m.sourcePreview);
  const hasCpp = Boolean(m.cppPreview);
  const hasFlows = Array.isArray(m.callFlows) && m.callFlows.length > 0;
  if (sidebarTab === "header" && !hasH) sidebarTab = hasCpp ? "cpp" : "overview";
  if (sidebarTab === "cpp" && !hasCpp) sidebarTab = hasH ? "header" : "overview";
  if (sidebarTab === "flow" && !hasFlows) sidebarTab = "overview";
  if (hasFlows && (!activeFlowFuncName || !m.callFlows.some(f => f.name === activeFlowFuncName))) {
    activeFlowFuncName = m.callFlows[0].name;
  }

  const srcLabelMap = { manual: "辞書メモ", comment: "コードコメント", auto: "自動解析" };
  const srcKind = m.summarySource || "auto";
  const srcLabel = srcLabelMap[srcKind] || "自動解析";
  const topHtml = `
    <div class="sb-top">
      <div class="sb-title-row">
        <h2>${escapeHtml(m.name)}</h2>
        <div class="sb-actions">
          <button class="btn" id="widenSbBtn">${sidebarWideMode ? "標準幅" : "広げる"}</button>
          ${(hasH || hasCpp) ? `<button class="btn" id="expandCodeBtn">全画面</button>` : ""}
        </div>
      </div>
      <div class="meta">レイヤー: <b>${escapeHtml(m.layer)}</b> / 合計 <b>${m.lines}</b> 行</div>
      ${m.header ? `<div class="meta">H: ${escapeHtml(m.header)}</div>` : ""}
      ${m.cpp ? `<div class="meta">CPP: ${escapeHtml(m.cpp)}</div>` : ""}
      <div class="class-summary-box">
        <div class="summary-head">
          <span>このクラスの役割 <span class="src-badge ${srcKind}">${srcLabel}</span></span>
          <div style="display:flex;gap:4px">
            <button class="copy-note-btn" id="editNoteBtn">${editingNoteModId === m.id ? "閉じる" : "編集"}</button>
            <button class="copy-note-btn" id="exportNotesBtn" title="編集した説明を含めて docs/ClassNotes.json をダウンロード">JSON保存</button>
          </div>
        </div>
        ${editingNoteModId === m.id ? `
          <textarea class="note-editor-area" id="noteEditorInput">${escapeHtml(m.summary || "")}</textarea>
          <div class="note-editor-actions">
            <button class="btn" id="saveNoteBtn" style="padding:3px 10px;font-size:11.5px">反映する</button>
          </div>
        ` : `<div style="white-space:pre-wrap">${escapeHtml(m.summary || "")}</div>`}
      </div>
      <div class="sb-subtabs">
        <button class="sb-subtab ${sidebarTab === "overview" ? "active" : ""}" data-sbtab="overview">概要・メンバ</button>
        ${hasFlows ? `<button class="sb-subtab ${sidebarTab === "flow" ? "active" : ""}" data-sbtab="flow">処理フロー</button>` : ""}
        ${hasH ? `<button class="sb-subtab ${sidebarTab === "header" ? "active" : ""}" data-sbtab="header">.h ヘッダ</button>` : ""}
        ${hasCpp ? `<button class="sb-subtab ${sidebarTab === "cpp" ? "active" : ""}" data-sbtab="cpp">.cpp 実装</button>` : ""}
      </div>
    </div>`;

  let bodyHtml = "";
  let bodyClass = "sb-body";
  if (sidebarTab === "overview") {
    if (m.classes.length > 0) {
      bodyHtml += `<h3>クラス定義 &amp; 継承</h3><div class="chip-list">`;
      for (const cn of m.classes) {
        const c = clsByName[cn];
        const base = c && c.bases.length ? ` : ${c.bases.join(", ")}` : "";
        const kids = c && c.children.length ? ` (派生:${c.children.length})` : "";
        bodyHtml += `<span class="chip" style="border-color:var(--gold)">${escapeHtml(cn + base + kids)}</span>`;
      }
      bodyHtml += `</div>`;
    }
    bodyHtml += `<h3>依存先 / includeしている (${m.deps.length})</h3><div class="chip-list">`;
    if (m.deps.length === 0) bodyHtml += `<span class="meta">なし</span>`;
    for (const d of m.deps) bodyHtml += `<span class="chip out" onclick="selectModule('${d}', true)">${escapeHtml(modById[d]?.name || d)}</span>`;
    bodyHtml += `</div>`;

    bodyHtml += `<h3>依存元 / includeされている (${m.usedBy.length})</h3><div class="chip-list">`;
    if (m.usedBy.length === 0) bodyHtml += `<span class="meta">なし</span>`;
    for (const u of m.usedBy) bodyHtml += `<span class="chip in" onclick="selectModule('${u}', true)">${escapeHtml(modById[u]?.name || u)}</span>`;
    bodyHtml += `</div>`;

    if (m.publicFuncs.length > 0 || m.privateFuncs.length > 0) {
      const renderFuncList = (list, isPub) => list.map((f, idx) => {
        const key = `${m.id}:${isPub ? "pub" : "priv"}:${idx}`;
        const isOpen = expandedFuncKeys.has(key);
        const prefix = isPub ? "+" : "-";
        const hasCmt = Boolean(f.comment);
        return `
          <li class="func-item ${isPub ? "pub" : "priv"} ${isOpen ? "open" : ""}" data-funckey="${escapeHtml(key)}">
            <div class="func-row">
              <span class="func-sig">${prefix} ${escapeHtml(f.sig)}</span>
              ${hasCmt ? `<span class="func-badge" title="コメントあり（クリックで表示）">説明</span>` : ""}
              <span class="func-chevron">▼</span>
            </div>
            <div class="func-detail-wrap">
              <div class="func-detail-inner">
                <div class="func-detail">
                  ${hasCmt ? `<div class="func-comment-box">${escapeHtml(f.comment)}</div>` : ""}
                  <div class="func-purpose-row">
                    <span><b>用途:</b> ${escapeHtml(f.purpose || "メンバ関数")} <span style="color:var(--muted)">(${escapeHtml(f.access || (isPub ? "public" : "private"))} / L.${f.line || "?"})</span></span>
                    ${hasH && f.line ? `<button class="btn jump-line-btn" data-line="${f.line}" style="padding:2px 8px;font-size:11px">.h の ${f.line} 行目へ</button>` : ""}
                  </div>
                  <div class="func-fullsig">${escapeHtml(f.fullSig || f.sig)}</div>
                </div>
              </div>
            </div>
          </li>`;
      }).join("");

      bodyHtml += `<h3>関数一覧 (public: ${m.publicFuncs.length} / private: ${m.privateFuncs.length}) <span style="font-weight:normal;font-size:11px;color:#64748b">※クリックでコメント・用途表示</span></h3><ul class="member-list">`;
      bodyHtml += renderFuncList(m.publicFuncs, true);
      bodyHtml += renderFuncList(m.privateFuncs, false);
      bodyHtml += `</ul>`;
    }
    if (m.members.length > 0) {
      bodyHtml += `<h3>メンバ変数 (${m.members.length})</h3><ul class="member-list">`;
      for (const v of m.members) bodyHtml += `<li>${escapeHtml(v)}</li>`;
      bodyHtml += `</ul>`;
    }
  } else if (sidebarTab === "flow") {
    const flows = m.callFlows || [];
    const flowByName = Object.fromEntries(flows.map(f => [f.name, f]));
    const curFn = flowByName[activeFlowFuncName] || flows[0];

    bodyHtml += `<h3>追跡する関数を選択 (${flows.length})</h3><div class="flow-func-bar">`;
    for (const fn of flows) {
      const isAct = curFn && fn.name === curFn.name;
      bodyHtml += `<button class="flow-func-chip ${isAct ? "active" : ""}" data-flowfn="${escapeHtml(fn.name)}">${escapeHtml(fn.name)} (${fn.calls.length})</button>`;
    }
    bodyHtml += `</div>`;

    if (curFn) {
      bodyHtml += `<div class="meta">定義: ${escapeHtml(curFn.file)} (L.${curFn.line})</div>`;

      if (curFn.calledBy && curFn.calledBy.length > 0) {
        bodyHtml += `<h3>呼び出し元 / Caller (${curFn.calledBy.length})</h3><div class="chip-list">`;
        for (const cb of curFn.calledBy) {
          bodyHtml += `<span class="chip in flow-jump-caller" data-mod="${escapeHtml(cb.modId)}" data-fn="${escapeHtml(cb.func)}">${escapeHtml(cb.modName)}::${escapeHtml(cb.func)}()</span>`;
        }
        bodyHtml += `</div>`;
      }

      const renderCallSteps = (fnObj, depth, pathPrefix) => {
        if (!fnObj || !fnObj.calls || fnObj.calls.length === 0) {
          return `<div class="meta" style="padding:4px 0">この関数内の他メソッド呼び出しはありません</div>`;
        }
        let html = `<ul class="${depth === 0 ? "flow-step-list" : "flow-nested"}">`;
        fnObj.calls.forEach((c, idx) => {
          const stepKey = `${pathPrefix}/${idx}:${c.func}`;
          const isSelf = c.kind === "self";
          const childFn = isSelf ? flowByName[c.func] : null;
          const canExpand = Boolean(childFn && childFn.calls && childFn.calls.length > 0 && depth < 3);
          const isOpen = expandedFlowSteps.has(stepKey);
          const tagText = isSelf
            ? (canExpand ? `自クラス (${childFn.calls.length})` : "自クラス")
            : `${c.targetClass} へ移動`;
          html += `
            <li class="flow-step ${isSelf ? "self" : "external"} ${isOpen ? "open" : ""}"
                data-stepkey="${escapeHtml(stepKey)}"
                data-kind="${isSelf ? "self" : "external"}"
                data-canexpand="${canExpand ? "1" : "0"}"
                data-targetmod="${escapeHtml(c.targetModId || "")}"
                data-targetfn="${escapeHtml(c.func || "")}">
              <div class="flow-step-head">
                <span class="flow-num">${idx + 1}</span>
                <span class="flow-expr" title="${escapeHtml(c.expr)} (L.${c.line})">${escapeHtml(c.expr)}</span>
                <span class="flow-tag">${escapeHtml(tagText)}</span>
              </div>
              ${canExpand ? `<div class="flow-nested-wrap"><div class="flow-nested-inner">${renderCallSteps(childFn, depth + 1, stepKey)}</div></div>` : ""}
            </li>`;
        });
        html += `</ul>`;
        return html;
      };

      bodyHtml += `<h3>処理の流れ / 実行順 (${curFn.calls.length} ステップ) <span style="font-weight:normal;font-size:11px;color:#64748b">※クリックで展開・相手クラスへ移動</span></h3>`;
      bodyHtml += renderCallSteps(curFn, 0, `${m.id}:${curFn.name}`);
    }
  } else if (sidebarTab === "header") {
    bodyClass = "sb-body code-mode";
    bodyHtml = `<div class="code-viewer" id="sbCodeViewer">${renderCodeHtml(m.sourcePreview, jumpToHeaderLine)}</div>`;
  } else {
    bodyClass = "sb-body code-mode";
    bodyHtml = `<div class="code-viewer" id="sbCodeViewer">${renderCodeHtml(m.cppPreview)}</div>`;
  }

  sb.innerHTML = `${topHtml}<div class="${bodyClass}">${bodyHtml}</div>`;

  const newBody = sb.querySelector(".sb-body");
  const newCode = sb.querySelector("#sbCodeViewer");
  if (keepScroll) {
    if (newBody) newBody.scrollTop = prevScrollTop;
    if (newCode) newCode.scrollTop = prevCodeScrollTop;
    if (anchorFuncKey && anchorViewportTop !== null && newBody) {
      const anchorEl = sb.querySelector(`.func-item[data-funckey="${CSS.escape(anchorFuncKey)}"]`);
      if (anchorEl) {
        const deltaY = anchorEl.getBoundingClientRect().top - anchorViewportTop;
        if (Math.abs(deltaY) > 1) newBody.scrollTop += deltaY;
      }
    }
  }

  sb.querySelectorAll(".sb-subtab").forEach(btn => {
    btn.addEventListener("click", () => {
      sidebarTab = btn.dataset.sbtab;
      renderSidebar();
      renderBlueprint(true);
    });
  });
  sb.querySelectorAll(".flow-func-chip").forEach(btn => {
    btn.addEventListener("click", () => {
      activeFlowFuncName = btn.dataset.flowfn;
      expandedFlowSteps.clear();
      renderSidebar();
      renderBlueprint(true);
    });
  });
  sb.querySelectorAll(".flow-jump-caller").forEach(chip => {
    chip.addEventListener("click", () => {
      const tMod = chip.dataset.mod;
      const tFn = chip.dataset.fn;
      if (!tMod || !modById[tMod]) return;
      sidebarTab = "flow";
      activeFlowFuncName = tFn;
      expandedFlowSteps.clear();
      selectModule(tMod, true, true);
    });
  });
  sb.querySelectorAll(".flow-step-head").forEach(head => {
    head.addEventListener("click", ev => {
      ev.stopPropagation();
      const li = head.closest(".flow-step");
      if (!li) return;
      const kind = li.dataset.kind;
      if (kind === "self") {
        if (li.dataset.canexpand === "1") {
          const sk = li.dataset.stepkey;
          if (expandedFlowSteps.has(sk)) {
            expandedFlowSteps.delete(sk);
            li.classList.remove("open");
          } else {
            expandedFlowSteps.add(sk);
            li.classList.add("open");
          }
        } else if (li.dataset.targetfn) {
          activeFlowFuncName = li.dataset.targetfn;
          expandedFlowSteps.clear();
          renderSidebar();
          renderBlueprint(true);
        }
      } else {
        const tMod = li.dataset.targetmod;
        const tFn = li.dataset.targetfn;
        if (tMod && modById[tMod]) {
          sidebarTab = (modById[tMod].callFlows && modById[tMod].callFlows.length > 0) ? "flow" : "overview";
          activeFlowFuncName = tFn;
          expandedFlowSteps.clear();
          selectModule(tMod, true, true);
        }
      }
    });
  });
  sb.querySelectorAll(".func-item").forEach(li => {
    li.addEventListener("click", ev => {
      if (ev.target.closest(".jump-line-btn")) return;
      const key = li.dataset.funckey;
      if (expandedFuncKeys.has(key)) {
        expandedFuncKeys.delete(key);
        li.classList.remove("open");
      } else {
        expandedFuncKeys.add(key);
        li.classList.add("open");
      }
    });
  });
  sb.querySelectorAll(".jump-line-btn").forEach(btn => {
    btn.addEventListener("click", ev => {
      ev.stopPropagation();
      jumpToHeaderLine = parseInt(btn.dataset.line, 10) || null;
      sidebarTab = "header";
      renderSidebar();
    });
  });
  if (sidebarTab === "header" && jumpToHeaderLine) {
    const targetRow = sb.querySelector(`.code-line[data-ln="${jumpToHeaderLine}"]`);
    if (targetRow) targetRow.scrollIntoView({ block: "center", behavior: "smooth" });
  }
  const widenBtn = document.getElementById("widenSbBtn");
  if (widenBtn) {
    widenBtn.addEventListener("click", () => {
      sidebarWideMode = !sidebarWideMode;
      sb.style.width = sidebarWideMode ? Math.min(window.innerWidth * 0.62, 860) + "px" : "480px";
      renderSidebar();
    });
  }
  const expandBtn = document.getElementById("expandCodeBtn");
  if (expandBtn) expandBtn.addEventListener("click", () => openCodeModal(m));
  const editNoteBtn = document.getElementById("editNoteBtn");
  if (editNoteBtn) {
    editNoteBtn.addEventListener("click", () => {
      editingNoteModId = (editingNoteModId === m.id) ? null : m.id;
      renderSidebar();
    });
  }
  const saveNoteBtn = document.getElementById("saveNoteBtn");
  if (saveNoteBtn) {
    saveNoteBtn.addEventListener("click", () => {
      const val = (document.getElementById("noteEditorInput")?.value || "").trim();
      if (val) {
        userNotes[m.name] = val;
        m.summary = val;
        m.summarySource = "manual";
        try { localStorage.setItem(LOCAL_NOTES_KEY, JSON.stringify(userNotes)); } catch {}
        if (nodeElements[m.id]) nodeElements[m.id].title = `${m.name}\n${m.summary}`;
      }
      editingNoteModId = null;
      renderSidebar();
    });
  }
  const exportNotesBtn = document.getElementById("exportNotesBtn");
  if (exportNotesBtn) exportNotesBtn.addEventListener("click", () => downloadClassNotesJson());
}

// Drag resizer for sidebar width
(() => {
  const resizer = document.getElementById("resizer");
  const sb = document.getElementById("sidebar");
  let resizing = false;
  resizer.addEventListener("mousedown", e => {
    e.preventDefault();
    resizing = true;
    resizer.classList.add("dragging");
    sb.classList.add("resizing");
  });
  window.addEventListener("mousemove", e => {
    if (!resizing) return;
    const newWidth = Math.max(300, Math.min(window.innerWidth * 0.82, window.innerWidth - e.clientX));
    sb.style.width = newWidth + "px";
    sidebarWideMode = newWidth > 620;
  });
  window.addEventListener("mouseup", () => {
    if (!resizing) return;
    resizing = false;
    resizer.classList.remove("dragging");
    sb.classList.remove("resizing");
  });
})();

function renderInheritance(area) {
  const roots = DATA.classes.filter(c => !c.bases.some(b => clsByName[b]) && c.children.length > 0)
    .sort((a, b) => b.children.length - a.children.length);
  function buildNode(cls) {
    const wrap = document.createElement("div");
    wrap.className = "tree-node";
    const item = document.createElement("div");
    item.className = "tree-item";
    item.innerHTML = `<b>${escapeHtml(cls.name)}</b><span class="pill">${escapeHtml(cls.layer)}</span>`;
    item.addEventListener("click", () => {
      const mid = cls.header.replace(/\.h$/, "");
      if (modById[mid]) selectModule(mid);
    });
    wrap.appendChild(item);
    for (const cn of cls.children) if (clsByName[cn]) wrap.appendChild(buildNode(clsByName[cn]));
    return wrap;
  }
  for (const r of roots) {
    if (layerFilter && r.layer !== layerFilter && !r.children.some(cn => clsByName[cn]?.layer === layerFilter)) continue;
    if (searchTerm && !r.name.toLowerCase().includes(searchTerm) && !r.children.some(cn => cn.toLowerCase().includes(searchTerm))) continue;
    const box = document.createElement("div");
    box.className = "tree-root";
    const head = document.createElement("div");
    head.className = "tree-item";
    head.style.borderColor = "var(--cyan)";
    head.innerHTML = `<b style="color:var(--cyan)">${escapeHtml(r.name)}</b><span class="pill">${escapeHtml(r.layer)}</span><span class="meta">派生: ${r.children.length}</span>`;
    head.addEventListener("click", () => {
      const mid = r.header.replace(/\.h$/, "");
      if (modById[mid]) selectModule(mid);
    });
    box.appendChild(head);
    for (const cn of r.children) if (clsByName[cn]) box.appendChild(buildNode(clsByName[cn]));
    area.appendChild(box);
  }
}

function renderRanking(area) {
  const sorted = [...DATA.modules]
    .filter(m => (!layerFilter || m.layer === layerFilter) && (!searchTerm || m.name.toLowerCase().includes(searchTerm)))
    .sort((a, b) => (b.usedBy.length + b.deps.length) - (a.usedBy.length + a.deps.length));
  const tbl = document.createElement("table");
  tbl.innerHTML = `<thead><tr><th>モジュール</th><th>レイヤー</th><th>行数</th><th>依存先(→)</th><th>被依存(←)</th><th>合計結合度</th></tr></thead><tbody></tbody>`;
  const tbody = tbl.querySelector("tbody");
  for (const m of sorted.slice(0, 70)) {
    const tr = document.createElement("tr");
    tr.innerHTML = `<td><b>${escapeHtml(m.name)}</b></td><td>${escapeHtml(m.layer)}</td><td>${m.lines}</td><td style="color:var(--cyan)">${m.deps.length}</td><td style="color:var(--orange)">${m.usedBy.length}</td><td><b>${m.deps.length + m.usedBy.length}</b></td>`;
    tr.addEventListener("click", () => selectModule(m.id));
    tbody.appendChild(tr);
  }
  area.appendChild(tbl);
}

function render() {
  const bp = document.getElementById("bpContainer");
  const list = document.getElementById("listArea");
  if (activeTab === "blueprint") {
    bp.style.display = "block";
    list.style.display = "none";
    renderBlueprint();
  } else {
    bp.style.display = "none";
    list.style.display = "block";
    list.innerHTML = "";
    if (activeTab === "inheritance") renderInheritance(list);
    else renderRanking(list);
  }
}

// Pan, Zoom & Click-empty-space-to-deselect on Blueprint canvas
const bpContainer = document.getElementById("bpContainer");
let isPanning = false, panMoved = false, panStartX = 0, panStartY = 0, panDownX = 0, panDownY = 0;
bpContainer.addEventListener("mousedown", e => {
  if (e.button !== 0) return;
  cancelCameraAnim();
  isPanning = true;
  panMoved = false;
  panDownX = e.clientX;
  panDownY = e.clientY;
  bpContainer.classList.add("panning");
  panStartX = e.clientX - panX;
  panStartY = e.clientY - panY;
});
window.addEventListener("mousemove", e => {
  if (!isPanning) return;
  if (Math.abs(e.clientX - panDownX) > 4 || Math.abs(e.clientY - panDownY) > 4) {
    panMoved = true;
  }
  panX = e.clientX - panStartX;
  panY = e.clientY - panStartY;
  updateTransform();
});
window.addEventListener("mouseup", () => {
  if (!isPanning) return;
  const wasClick = !panMoved;
  isPanning = false;
  bpContainer.classList.remove("panning");
  if (wasClick && selectedId !== null) {
    selectedId = null;
    render();
    renderSidebar();
  }
});
bpContainer.addEventListener("wheel", e => {
  e.preventDefault();
  cancelCameraAnim();
  const rect = bpContainer.getBoundingClientRect();
  const mx = e.clientX - rect.left;
  const my = e.clientY - rect.top;
  const oldZoom = zoom;
  zoom = Math.min(2.0, Math.max(0.15, zoom * (e.deltaY < 0 ? 1.12 : 0.89)));
  panX = mx - (mx - panX) * (zoom / oldZoom);
  panY = my - (my - panY) * (zoom / oldZoom);
  updateTransform();
}, { passive: false });

function computeFitCamera(posMap = nodePositions) {
  const visible = getVisibleModules();
  if (visible.length === 0) return null;
  let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
  for (const m of visible) {
    const p = posMap[m.id];
    if (!p) continue;
    minX = Math.min(minX, p.x);
    minY = Math.min(minY, p.y - 46);
    maxX = Math.max(maxX, p.x + 240);
    maxY = Math.max(maxY, p.y + 110);
  }
  if (!isFinite(minX)) return null;
  const cw = bpContainer.clientWidth || 900;
  const ch = bpContainer.clientHeight || 600;
  const pad = 36;
  const w = Math.max(1, maxX - minX);
  const h = Math.max(1, maxY - minY);
  const z = Math.min(1.0, Math.max(0.2, Math.min((cw - pad * 2) / w, (ch - pad * 2) / h)));
  return { zoom: z, panX: pad - minX * z, panY: pad - minY * z };
}

function fitToVisibleNodes(animate = true) {
  const cam = computeFitCamera();
  if (!cam) return;
  if (animate) {
    animateCameraTo(cam.panX, cam.panY, cam.zoom, 340);
  } else {
    panX = cam.panX;
    panY = cam.panY;
    zoom = cam.zoom;
    updateTransform();
  }
}

// Controls
document.querySelectorAll(".tabs .btn").forEach(btn => {
  btn.addEventListener("click", () => {
    document.querySelectorAll(".tabs .btn").forEach(b => b.classList.remove("active"));
    btn.classList.add("active");
    activeTab = btn.dataset.tab;
    render();
  });
});
document.getElementById("searchInput").addEventListener("input", e => { searchTerm = e.target.value.trim().toLowerCase(); render(); });
layerSelect.addEventListener("change", e => { layerFilter = e.target.value; render(); fitToVisibleNodes(true); });
document.getElementById("layoutMode").addEventListener("change", e => {
  animateLayoutTo(e.target.value, true);
});
document.getElementById("focusBtn").addEventListener("click", e => {
  focusNeighborsOnly = !focusNeighborsOnly;
  e.target.textContent = `選択周辺のみ表示: ${focusNeighborsOnly ? "ON" : "OFF"}`;
  e.target.classList.toggle("active", focusNeighborsOnly);
  render();
  fitToVisibleNodes(true);
});
document.getElementById("fitBtn").addEventListener("click", () => fitToVisibleNodes(true));
document.getElementById("clearBtn").addEventListener("click", () => { selectedId = null; render(); renderSidebar(); });
document.getElementById("closeModalBtn").addEventListener("click", () => { document.getElementById("codeModal").style.display = "none"; });
window.addEventListener("keydown", e => {
  if (e.key === "Escape") {
    const modal = document.getElementById("codeModal");
    if (modal.style.display === "flex") {
      modal.style.display = "none";
    } else if (selectedId !== null) {
      selectedId = null;
      render();
      renderSidebar();
    }
  }
});

render();
renderSidebar();
fitToVisibleNodes(false);
</script>
</body>
</html>
"""


def main() -> int:
    if not APP_ROOT.exists():
        print(f"Error: {APP_ROOT} not found", file=sys.stderr)
        return 1

    data = parse_app_codebase()
    OUTPUT_HTML.parent.mkdir(parents=True, exist_ok=True)
    html = HTML_TEMPLATE.replace("__DATA_JSON__", json.dumps(data, ensure_ascii=False))
    OUTPUT_HTML.write_text(html, encoding="utf-8")
    print(
        f"Generated Blueprint map: {OUTPUT_HTML} "
        f"(modules={data['stats']['totalModules']}, classes={data['stats']['totalClasses']}, "
        f"edges={data['stats']['totalEdges']}, cycles={data['stats']['directCycles']})"
    )
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
