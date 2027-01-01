#!/usr/bin/env python3
"""What a new issue lacks: a title made from its form if it has none, and the label of its version.

    issue_title.py EVENT.json    the event of GitHub Actions; prints JSON: {"title": ..., "label": ...}, each only if needed
    issue_title.py --test
"""
import json
import re
import sys

LONGEST = 100
# What a title may consist of and still say nothing.
EMPTY = re.compile(r"(\s|[^\w]|_|\b(device|program|programs|bug|issue|problem|report|pocketnt|paddesk|help|help me|test|title|"
                   r"端末|プログラム|不具合|動作報告|タイトル|\d+)\b)*", re.I)


def fields(body):
    """The answers of a form, by their headings."""
    out = {}
    for part in re.split(r"^### ", body.replace("\r", ""), flags=re.M)[1:]:
        name, _, text = part.partition("\n")
        text = text.strip()
        out.setdefault(name.strip(), "" if text in ("_No response_", "_回答なし_") else text)
    return out


def line(text):
    """The first line that says something: no log, no link to a file, no code."""
    for one in text.split("\n"):
        one = one.strip()
        if one.startswith("```") or re.match(r"(?:PocketNT|PadDesk) \d", one):
            return ""
        one = re.sub(r"!?\[[^\]]*\]\([^)]*\)|<[^>]*>|https?://\S+", "", one).strip(" \t-*#>`")
        if len(re.sub(r"\W", "", one)) >= 3:
            return one
    return ""


def short(text):
    text = " ".join(text.split())
    return text if len(text) <= LONGEST else text[:LONGEST - 1].rsplit(" ", 1)[0] + "…"


def title(old, form):
    if not EMPTY.fullmatch(old):
        return ""
    # GitHub submits the translated labels as Markdown headings. Keep accepting the old forms.
    def get(*starts):
        return next((v for k, v in form.items() if k.startswith(starts)), "")

    program = line(get("Program, version", "プログラム名、バージョン"))
    if re.fullmatch(r"(arm|x|x86[-_ ]?)?(64|86|32)([- ]?bit)?", program, re.I):
        program = ""  # only the kind of processor
    steps = get("What you do", "再現手順")
    if program or steps:
        return short(": ".join(filter(None, [program, line(steps)])))
    phone = line(get("Phone and", "端末名と Android"))
    what = line(get("What happens", "実際の動作"))
    far = line(get("How far", "どこまで動作"))
    if what and far in ("Programs run, with problems", "All that I tried works",
                        "プログラムは動くが問題がある", "試した範囲では正常に動作する"):
        far = ""  # it adds nothing to what they wrote
    said = ": ".join(filter(None, [far, what]))
    return short(said + (" (" + phone + ")" if phone else "")) if said else ""


def version(form, body):
    stated = next((v for k, v in form.items() if k.startswith(("PocketNT version", "PadDesk のバージョン"))), "")
    for text, pattern in ((stated, r"\b(0\.\d{1,2}\.\d{1,2})\b"), (body, r"(?:PocketNT|PadDesk)[- ](0\.\d{1,2}\.\d{1,2})\b")):
        found = re.search(pattern, text)
        if found:
            return found.group(1)
    return ""


def look(issue):
    body = issue.get("body") or ""
    form = fields(body)
    out = {"title": title(issue["title"], form), "label": version(form, body)}
    return {k: v for k, v in out.items() if v}


def test():
    device = ("### Phone and Android version\n\nONEPLUS A5000, Android 10\n\n### PocketNT version and language of Windows\n\n0.2.9\n\n"
              "### How far does it get?\n\n%s\n\n### What happens\n\n%s\n\n### Log\n\nPocketNT 0.2.8, in id-ID")
    program = "### Program, version, and where to get it\n\nArgus 3\n\n### PocketNT version, language of Windows, phone\n\nnew\n\n" \
              "### What you do, what you expect, what happens\n\nIt closes at once\n\n### Log\n\n[PocketNT-0.2.5-X-1.txt](https://x)"
    dark = "The desktop does not appear"
    tablet = ("### 端末名と Android のバージョン\n\nタブレット A、Android 15\n\n"
              "### PadDesk のバージョンと Windows の言語\n\n0.3.3、日本語\n\n"
              "### どこまで動作しましたか？\n\nプログラムは動くが問題がある\n\n### 実際の動作\n\n音が遅れる")
    app = ("### プログラム名、バージョン、入手先\n\nArgus 3\n\n### 再現手順、期待した動作、実際の動作\n\n"
           "起動するとすぐに終了する\n\n### ログ\n\n[PadDesk-0.3.2-X.txt](https://x)")
    cases = [
        ("[端末]", tablet, {"title": "音が遅れる (タブレット A、Android 15)", "label": "0.3.3"}),
        ("画面が止まる", tablet, {"label": "0.3.3"}),
        ("[プログラム]", app, {"title": "Argus 3: 起動するとすぐに終了する", "label": "0.3.2"}),
        ("提案", "### PadDesk のバージョンと端末名\n\n0.3.3、タブレット A", {"label": "0.3.3"}),
        ("[Device] ", device % (dark, "[a.txt](https://x/a.txt)"), {"title": dark + " (ONEPLUS A5000, Android 10)", "label": "0.2.9"}),
        ("[Device]", device % ("Programs run, with problems", "Sound is late"), {"title": "Sound is late (ONEPLUS A5000, Android 10)", "label": "0.2.9"}),
        ("[Program]", program, {"title": "Argus 3: It closes at once", "label": "0.2.5"}),
        ("67", device % (dark, "_No response_"), {"title": dark + " (ONEPLUS A5000, Android 10)", "label": "0.2.9"}),
        ("Vertical mode", "please", {}),
        ("用不了加速器", "", {}),
        ("[Device] Techno", device % (dark, ""), {"label": "0.2.9"}),
        ("", None, {}),
    ]
    for old, body, want in cases:
        got = look({"title": old, "body": body})
        assert got == want, (old, got, want)
    print("issue_title: ok")


if __name__ == "__main__":
    if sys.argv[1:] == ["--test"]:
        test()
    else:
        with open(sys.argv[1], encoding="utf-8") as f:
            print(json.dumps(look(json.load(f)["issue"]), ensure_ascii=False))
