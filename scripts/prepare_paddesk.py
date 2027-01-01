#!/usr/bin/env python3
"""PadDesk の上書き更新用 APK を作成し、指定時だけ GitHub に下書きを保存する。"""
import argparse
import base64
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
import zipfile

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "build-apk"
REPO = "linerpanty/PadDesk"
REMOTE = f"https://github.com/{REPO}.git"
APP = "dev.linerpanty.paddesk"
# The public certificate of the first PadDesk build (0.3.3, code 53). The private key stays outside git.
LEGACY_CERT = "6944ec05cc1da84b3e2f40d31cea93fdc2de601043fbbc02a77d2a155da9b04c"
CERT = "884a0e304d34ce0e1a297d382896d326dc49dbbfbff3a966f352d1fc06c3123b"


def require(ok, message):
    if not ok:
        raise ValueError(message)


def version(value):
    require(re.fullmatch(r"(?:0|[1-9][0-9]*)(?:\.(?:0|[1-9][0-9]*)){2}", value), f"バージョンが不正です {value}")
    return tuple(map(int, value.split(".")))


def release_tag(item):
    tag = item["tag_name"]
    # When editing a draft GitHub can replace its tag with a temporary untagged-… value.
    title = re.fullmatch(r"PadDesk ([0-9]+\.[0-9]+\.[0-9]+)", item.get("name") or "")
    if title:
        expected = "v" + title[1]
        if item.get("draft") and tag.startswith("untagged-"):
            return expected
        require(tag == expected, f"リリースのタイトルとタグが一致しません。{tag} / {expected}")
    return tag


def check_version(name, code, releases):
    current = version(name)
    require("4" not in name + str(code), "PadDesk のバージョン番号には 4 を使えません。")
    require(current > (0, 3, 3) and 53 < code <= 2100000000, "最初の検証版より新しいバージョンと versionCode が必要です。")
    for previous in releases:
        tag = release_tag(previous)
        if not re.fullmatch(r"v[0-9]+\.[0-9]+\.[0-9]+", tag):
            require(APP not in (previous.get("body") or ""), f"PadDesk のリリース番号を確認できません。{tag}")
            continue
        require(current > version(tag[1:]), f"{tag} 以降のバージョンが下書きまたはリリースにあります。")
        numbers = re.findall(r"^- versionCode ([0-9]+)\r?$", previous.get("body") or "", re.M)
        require(len(numbers) == 1, f"{tag} の説明末尾に「- versionCode 番号」を 1 行だけ記載してください。")
        require(code > int(numbers[0]), f"versionCode は {tag} の {numbers[0]} より大きくしてください。")


def output(*args):
    return subprocess.check_output(args, text=True, cwd=ROOT).strip()


def check_namespace(manifest):
    # Android provider authorities must also be unique across installed packages.
    # Check the compiled manifest after aapt2 has renamed the package.
    values = re.findall(r'\bandroid:authorities\([^)]*\)="([^"]+)"', manifest)
    names = [name for value in values for name in value.split(";")]
    required = {f"{APP}.files", f"{APP}.documents"}
    require(required.issubset(names) and len(set(names)) == len(names)
            and all(name.startswith(APP + ".") for name in names),
            "ファイル共有の識別子が PadDesk 版と一致しません。")
    tasks = re.findall(r'\bandroid:taskAffinity\([^)]*\)="([^"]+)"', manifest)
    require(f"{APP}.apps" in tasks and all(task.startswith(APP + ".") for task in tasks),
            "アプリのタスク識別子が PadDesk 版と一致しません。")


def check_lineage(text):
    chain = re.findall(r"^Signer #\d+ in lineage certificate SHA-256 digest: (\w+)$", text, re.M)
    require(chain == [LEGACY_CERT, CERT], "署名履歴が一致しません。")
    first = text.split("Signer #2")[0]
    require(re.search(r"Has installed data capability\s*:\s*true", first)
            and re.search(r"Has rollback capability\s*:\s*false", first),
            "旧署名のデータ移行またはロールバック権限が不正です。")


def notice_files():
    directory = ROOT / "third-party-notices"
    if (ROOT / ".git").exists():
        # Never ship untracked or ignored files left in a developer's checkout.
        files = subprocess.check_output(["git", "ls-files", "-z", "--", "third-party-notices"], cwd=ROOT)
        notices = [ROOT / file for file in files.decode("utf-8").split("\0") if file]
    else:
        # GitHub source archives have no .git directory.
        notices = [p for p in directory.rglob("*") if p.is_file() and not p.name.startswith(".")]
    require(notices, "third-party-notices が空です。")
    notices.extend(ROOT / name for name in ("LICENSE", "ADDITIONAL-TERMS.md", "CHANGELOG.md"))
    for path in notices:
        require(path.is_file() and not path.is_symlink() and path.stat().st_size,
                f"ライセンス関連ファイルを確認してください {path.name}")
    return {"assets/notices/" + p.relative_to(ROOT).as_posix(): p for p in notices}


def check_notices(package):
    expected = notice_files()
    found = [p for p in package.namelist() if p.startswith("assets/notices/") and not p.endswith("/")]
    require(sorted(found) == sorted(expected), "APK のライセンス関連ファイル一覧が異なります。")
    for name, path in expected.items():
        require(package.read(name).replace(b"\r\n", b"\n") == path.read_bytes().replace(b"\r\n", b"\n"),
                f"APK のライセンス関連ファイルがソースと異なります {name}")


def verify(apk, tools, name, code):
    certs = output(tools / ("apksigner.bat" if os.name == "nt" else "apksigner"), "verify", "--print-certs", apk)
    digests = re.findall(r"^Signer #\d+ certificate SHA-256 digest: (\w+)$", certs, re.M)
    require(digests == [CERT], "PadDesk の配布用署名が一致しません。")
    if code >= 66:
        signer = tools / ("apksigner.bat" if os.name == "nt" else "apksigner")
        check_lineage(output(signer, "lineage", "--in", apk, "--print-certs", "-v"))
    output(tools / "zipalign", "-c", "-p", "4", apk)
    info = output(tools / "aapt2", "dump", "badging", apk)
    require(info.startswith(f"package: name='{APP}' versionCode='{code}' versionName='{name}' "),
            "アプリ ID またはバージョンが一致しません。")
    require("application-debuggable" not in info and "application-label:'PadDesk'" in info,
            "デバッグ不可の PadDesk が必要です。")
    check_namespace(output(tools / "aapt2", "dump", "xmltree", "--file", "AndroidManifest.xml", apk))
    expected = {"classes.dex", "assets/pntshell.exe", "assets/pntvk.json"}
    expected.update(f"lib/arm64-v8a/lib{n}.so" for n in ("pocketnt", "pntgpu", "pntsetup", "pntsound", "pntframe", "pntbuf", "pntvk"))
    expected.update(f"assets/pnt{n}{cpu}.dll" for n in ("d3d", "audio", "sxs", "ui", "gl", "vk") for cpu in ("", "32", "64"))
    if code >= 67:
        expected.add("lib/arm64-v8a/libpntvideo.so")
        expected.update(f"assets/pntvideo{cpu}.dll" for cpu in ("", "32", "64"))
    with zipfile.ZipFile(apk) as package:
        require(package.testzip() is None, "APK が破損しています。")
        missing = expected - {i.filename for i in package.infolist() if i.file_size > 0}
        require(not missing, f"APK の必須ファイルが不足しています {sorted(missing)}")
        if code >= 68:
            check_notices(package)
        if code >= 66:
            dex = package.read("classes.dex")
            urls = set(re.findall(rb"https://github.com/linerpanty/[A-Za-z0-9_.-]+", dex))
            require(urls == {f"https://github.com/{REPO}".encode()},
                    "PadDesk の配布先が不正です。")
        descriptor = json.loads(package.read("assets/pntvk.json"))
        source = json.loads((ROOT / "driver/vulkan/pntvk.json").read_bytes())
        require(descriptor == source, "APK の Vulkan ドライバー設定が現在のソースと一致しません。")
    return hashlib.sha256(apk.read_bytes()).hexdigest()


def api(path):
    return json.loads(output("gh", "api", f"repos/{REPO}{path}"))


def releases():
    page = 1
    while True:
        items = api(f"/releases?per_page=100&page={page}")
        yield from items
        if len(items) < 100:
            return
        page += 1


def check_target(*, assets=False):
    require(not output("git", "status", "--porcelain"), "先にソースをコミットしてください。")
    repo = api("")
    require(repo["full_name"] == REPO and (repo["private"] or assets), "指定の PadDesk リポジトリで、非公開の場合を除き --assets が必要です。")
    sha = output("git", "rev-parse", "HEAD")
    require(sha == api("/git/ref/heads/main")["object"]["sha"], "先にリポジトリの main にプッシュしてください。")
    return sha


def download_links(commit):
    base = f"https://github.com/{REPO}/raw/{commit}"
    return f"**[PadDesk.apk をダウンロード]({base}/PadDesk.apk)** · [SHA-256]({base}/PadDesk.apk.sha256)"


def store_downloads(sha, name, code, digest, apk, checksum):
    """Keep immutable links for each draft even when the credentials work only on git and api.github.com."""
    ref = "refs/heads/paddesk-apk"
    listing = output("git", "ls-remote", "--heads", REMOTE, ref)
    parent = listing.split()[0] if listing else None
    if parent:
        output("git", "fetch", "--quiet", "--no-tags", REMOTE, ref)
        require(output("git", "rev-parse", "FETCH_HEAD") == parent, "APK ブランチが変更されました。再確認してください。")
        require(output("git", "ls-tree", "--name-only", parent).splitlines() ==
                ["PadDesk.apk", "PadDesk.apk.sha256", "README.md"], "APK ブランチに別のファイルがあります。")

    readme = (f"# PadDesk {name}\n\n"
              f"Android タブレット向けの署名済み APK です。[この版のガイドと確認項目](https://github.com/{REPO}/blob/{sha}/docs/tablet.md)をご覧ください。\n\n"
              f"{download_links('refs/heads/paddesk-apk')}\n\n"
              "更新時は Windows で作業を保存し、アプリをアンインストールせず上書きしてください。\n\n"
              f"[操作と動作条件](https://github.com/{REPO}/blob/main/docs/tablet.md) · "
              f"[対応するソースコード](https://github.com/{REPO}/tree/{sha}) · "
              f"[ライセンス](https://github.com/{REPO}/blob/{sha}/docs/license.md)\n\n"
              f"- アプリ ID `{APP}`\n- versionCode {code}\n- SHA-256 `{digest}`\n")
    files = {apk.name: apk.read_bytes(), checksum.name: checksum.read_bytes(), "README.md": readme.encode()}
    require(hashlib.sha256(files["PadDesk.apk"]).hexdigest() == digest and
            files["PadDesk.apk.sha256"] == f"{digest}  PadDesk.apk\n".encode("ascii"), "APK の内容が変わりました。")
    entries = []
    for filename, data in files.items():
        blob = subprocess.check_output(["git", "hash-object", "-w", "--stdin"], input=data, cwd=ROOT).decode().strip()
        entries.append(f"100644 blob {blob}\t{filename}\n")
    tree = subprocess.check_output(["git", "mktree"], input="".join(entries).encode("ascii"), cwd=ROOT).decode("ascii").strip()
    if parent and output("git", "rev-parse", parent + "^{tree}") == tree:
        commit = parent  # A previous attempt stopped between uploading and creating the draft.
    else:
        if parent:
            old = output("git", "show", parent + ":README.md")
            title = re.match(r"^# PadDesk ([0-9.]+)\n", old)
            require(title, "既存の APK ブランチが PadDesk のものか確認できません。")
            if title[1] != name or f"/tree/{sha})" not in old:
                check_version(name, code, [{"tag_name": f"v{title[1]}", "body": old}])
        parents = ["-p", parent] if parent else []
        commit = output("git", "commit-tree", tree, *parents, "-m", f"PadDesk {name} の署名済み APK とチェックサム")
        subprocess.run(["git", "push", "--quiet", REMOTE, f"{commit}:{ref}"], cwd=ROOT, check=True)
    check_downloads(commit, files)
    return commit


def check_downloads(commit, files):
    tree = api(f"/git/trees/{commit}")["tree"]
    require({i["path"] for i in tree} == files.keys(), "GitHub の APK ブランチのファイル一覧が一致しません。")
    for item in tree:
        # The contents API does not provide inline data for APKs over 1 MiB.
        blob = api(f"/git/blobs/{item['sha']}")
        require(blob["encoding"] == "base64" and base64.b64decode(blob["content"]) == files[item["path"]],
                f"GitHub から取得した {item['path']} の内容が異なります。")


def check_draft(tag, sha, body, files):
    """Check the actual draft and re-download both assets through GitHub's authenticated API."""
    # GitHub can briefly return the pre-creation list. Only retry the read.
    for delay in (0, 1, 2, 4, 8):
        if delay:
            time.sleep(delay)
        draft = next((item for item in releases() if release_tag(item) == tag), None)
        if draft is not None:
            break
    else:
        raise ValueError(f"{tag} の下書きが一覧に反映されません。再作成する前に GitHub のリリース一覧を確認してください。")
    require(draft["draft"] and draft["target_commitish"] == sha, f"{tag} の下書きと対象コミットを確認できません。")
    require(draft["body"].replace("\r\n", "\n").strip() == body.strip(), "下書きの説明やリンクが異なります。")
    assets = {asset["name"]: asset for asset in draft["assets"]}
    for file in files:
        asset = assets.get(file.name)
        require(asset and asset["state"] == "uploaded" and asset["size"] == file.stat().st_size,
                f"下書きの {file.name} が不足しているか、サイズが異なります。")
        data = subprocess.check_output(["gh", "api", "-H", "Accept: application/octet-stream",
                                        f"repos/{REPO}/releases/assets/{asset['id']}"], cwd=ROOT)
        require(data == file.read_bytes(), f"下書きから取得した {file.name} の内容が異なります。")
    return draft["html_url"]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--draft", type=Path, metavar="NOTES.md", help="指定した変更点を添えて GitHub に下書きを作成")
    parser.add_argument("--assets", action="store_true", help="専用ブランチを使わず APK と SHA-256 を下書きに添付")
    parser.add_argument("--verify", type=Path, metavar="APK", help="ビルドせず、現在の版の署名済み APK だけを検証")
    args = parser.parse_args()
    require(not args.assets or args.draft, "--assets には --draft が必要です。")
    require(not (args.draft and args.verify), "--draft と --verify は同時に指定できません。")
    name, number = (ROOT / "app/paddesk/version").read_text().split()
    code = int(number)
    check_version(name, code, [])
    sdk = Path(os.environ.get("ANDROID_HOME") or os.environ["ANDROID_SDK_ROOT"])
    tools = sdk / "build-tools/36.0.0"
    if args.verify:
        print(verify(args.verify.resolve(), tools, name, code), args.verify)
        return
    if args.draft:
        notes = args.draft.read_text(encoding="utf-8").strip()
        require(notes, "リリースの変更点を記入してください。")
        require(not re.search(r"^- versionCode ", notes, re.M), "versionCode の行は自動で追加されます。")
        sha = check_target(assets=args.assets)
        check_version(name, code, releases())
    require(shutil.which("zig"), "Zig をインストールしてください。")
    require(Path(os.environ.get("POCKETNT_KEYSTORE", "")).is_file(), "POCKETNT_KEYSTORE に配布用の署名鍵を指定してください。")
    require(Path(os.environ.get("PADDESK_LINEAGE", "")).is_file(), "PADDESK_LINEAGE に署名履歴を指定してください。")
    subprocess.run(["./scripts/test_pad_host.sh"], cwd=ROOT, check=True)
    subprocess.run(["./scripts/build_apk.sh"], cwd=ROOT, check=True,
                   env=dict(os.environ, POCKETNT_APP_ID=APP, POCKETNT_RELEASE="1"))
    built = OUT / "PocketNT.apk"
    digest = verify(built, tools, name, code)
    apk = OUT / "PadDesk.apk"
    shutil.copyfile(built, apk)
    checksum = OUT / "PadDesk.apk.sha256"
    checksum.write_bytes(f"{digest}  {apk.name}\n".encode("ascii"))
    print(f"PadDesk {name} (versionCode {code})  {apk}\nSHA-256  {digest}", flush=True)
    if not args.draft:
        return

    require(check_target(assets=args.assets) == sha, "ビルド中にソースが変更されました。")
    check_version(name, code, releases())
    if args.assets:
        base = f"https://github.com/{REPO}/releases/download/v{name}"
        links = f"**[PadDesk.apk をダウンロード]({base}/PadDesk.apk)** · [SHA-256]({base}/PadDesk.apk.sha256)"
    else:
        commit = store_downloads(sha, name, code, digest, apk, checksum)
        links = download_links(commit)
    require(check_target(assets=args.assets) == sha, "配布準備中にソースが変更されました。")
    check_version(name, code, releases())
    body = (f"{links}\n\n{notes}\n\n## インストールと更新\n\n"
            f"上のリンクから **PadDesk.apk** をダウンロードし、Android で開いてください。"
            f"更新する場合は作業を保存し、PadDesk をアンインストールせずに上書きしてください。\n\n"
            f"[動作条件と設定](https://github.com/{REPO}/blob/{sha}/docs/tablet.md) · "
            f"[ソースコード](https://github.com/{REPO}/tree/{sha}) · [ライセンス](https://github.com/{REPO}/blob/{sha}/LICENSE)\n\n"
            f"- アプリ ID `{APP}`\n- versionCode {code}\n- SHA-256 `{digest}`\n")
    attachments = [apk, checksum] if args.assets else []
    subprocess.run(["gh", "release", "create", f"v{name}", "--repo", REPO, "--target", sha, "--draft",
                    "--title", f"PadDesk {name}", "--notes-file", "-", *attachments],
                   input=body, text=True, cwd=ROOT, check=True)
    url = check_draft(f"v{name}", sha, body, attachments)
    print(f"ダウンロード用リンクを含む下書きを確認しました。{url}\n公開前に AGENTS.md の実機確認を完了してください。")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, KeyError, subprocess.CalledProcessError, zipfile.BadZipFile) as error:
        sys.exit(f"PadDesk の準備を中止しました。{error}")
