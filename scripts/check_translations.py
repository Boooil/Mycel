"""Validate the checked-in Qt catalog and flag unreviewed UI literals."""
from collections import Counter
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[1]
catalog = ET.parse(ROOT / "translations/mycel_zh_CN.ts")
errors = []
active = set()


def signature(text):
    return (
        Counter(re.findall(r"%L?(?:\d+|n)", text)),
        text.replace("&&", "").count("&"),
        re.findall(r"</?[A-Za-z][^>]*>", text),
        text.count("\n"),
        text.startswith("\n"),
        text.endswith("\n"),
    )


for context in catalog.findall("context"):
    for message in context.findall("message"):
        source = message.findtext("source")
        translation = message.find("translation")
        if translation is not None and translation.get("type") in {"obsolete", "vanished"}:
            continue
        key = context.findtext("name"), source
        if key in active:
            errors.append(f"Duplicate {key!r}")
        active.add(key)
        if translation is None or translation.get("type") or not (translation.text or "").strip():
            errors.append(f"Missing translation for {key!r}")
        elif signature(source) != signature(translation.text):
            errors.append(f"Formatting mismatch for {key!r}")

for source in ("検索", "パターン1", "設定", "ルートフォルダに .mycel フォルダがありません。"):
    if ("Mycel", source) not in active:
        errors.append(f"Missing key {source}")

# Language self-names, third-party image alt text, and Markdown grammar.
exceptions = {
    "node_item.h": {"<pre>%1</pre>"},
    "main_window_core.cpp": {"简体中文", "日本語"},
    "tree_model.h": {"見出し画像", "画像"},
    "markdown_document.h": {"々仝〆〇ヶ"},
}
for path in (ROOT / "src").iterdir():
    if path.suffix not in {".h", ".hpp", ".cpp"}:
        continue
    text = path.read_text(encoding="utf-8")
    for match in re.finditer(r'QStringLiteral\(\s*"([^"\n]*)"', text):
        value = match[1]
        if value in exceptions.get(path.name, set()) or value == "Mycel":
            continue
        prefix = text[max(0, match.start() - 60):match.start()]
        ui = re.search(r"(?:addAction|addMenu|setToolTip|setPlaceholderText|setAccessibleName|"
                       r"setStatusTip|QAction|QPushButton|QLabel|setWindowTitle)\(\s*$", prefix)
        if re.search(r"[ぁ-ヿ一-鿿]", value) or (ui and re.search("[A-Za-z]{3}", value)):
            line = text.count("\n", 0, match.start()) + 1
            errors.append(f"Review literal {path.name}:{line} {value!r}")

if errors:
    sys.exit("\n".join(errors))
print(f"{len(active)} active translations validated")
