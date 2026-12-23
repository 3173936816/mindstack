#!/usr/bin/env python3
"""MindStack 脚手架工具。

用法：
    python3 scaffold.py new <directory> [--name <name>]
        [--template <path>] [--repo <url>] [--ref <ref>]

从 MindStack 仓库生成一个新的框架项目（不包含 test/ 测试用例）。
模板来源优先级：
    1. --template 指定的本地 MindStack 目录
    2. 环境变量 MINDSTACK_TEMPLATE 指定的本地目录
    3. 脚本所在仓库（脚本位于 MindStack 仓库内时）
    4. 当前目录向上找到的 MindStack 仓库
    5. 从 GitHub 仓库下载（默认 3173936816/mindstack 的 dev 分支）
"""

import argparse
import io
import os
import re
import shutil
import sys
import tarfile
import tempfile
import urllib.error
import urllib.request
from pathlib import Path


DEFAULT_REPO = "https://github.com/3173936816/mindstack"
DEFAULT_REF = "dev"

TEMPLATE_DIRS = [
    "core",
    "app",
    "config",
]

TEMPLATE_FILES = [
    "CMakeLists.txt",
    "main.cc",
    ".gitignore",
    "CODING_STANDARDS.md",
    "deps/deps_install.py",
    "scripts/http_stress.py",
]

README_TEMPLATE = """# {name}

基于 MindStack 的后端服务项目。

## 构建

```bash
cd deps
python3 deps_install.py
cd ..

cmake -S . -B build
cmake --build build -j
```

## 运行

`main.cc` 启动时会 `chdir("..")` 回到项目根目录，因此请从 `build` 目录启动：

```bash
cd build
./{cmake_name}
```

默认监听 `0.0.0.0:5000`，可通过环境变量 `MINDSTACK_ENV` 选择
`config/config.<env>.json` 覆盖默认配置。

## 目录结构

- `app/`：controller / service / middleware / helper / schedule / view / public
- `core/`：框架核心头文件
- `config/`：JSON 配置
- `deps/deps_install.py`：依赖安装脚本
- `scripts/http_stress.py`：简易 HTTP 压测脚本
"""


def looks_like_project(path):
    return (
        (path / "CMakeLists.txt").is_file()
        and (path / "core").is_dir()
        and (path / "app").is_dir()
    )


def find_local_template(explicit):
    candidates = []

    if explicit:
        candidates.append(Path(explicit).resolve())

    env_path = os.environ.get("MINDSTACK_TEMPLATE")

    if env_path:
        candidates.append(Path(env_path).resolve())

    script_root = Path(__file__).resolve().parent.parent
    candidates.append(script_root)

    cwd = Path.cwd().resolve()
    candidates.append(cwd)
    candidates.extend(cwd.parents)

    for candidate in candidates:
        if looks_like_project(candidate):
            return candidate

    return None


def download_template(repo, ref, target):
    repo = repo.rstrip("/")

    if repo.endswith(".git"):
        repo = repo[:-4]

    urls = [
        repo + "/archive/refs/heads/" + ref + ".tar.gz",
        repo + "/archive/refs/tags/" + ref + ".tar.gz",
    ]
    last_error = None

    for url in urls:
        try:
            request = urllib.request.Request(
                url,
                headers={"User-Agent": "mindstack-scaffold"},
            )

            with urllib.request.urlopen(request, timeout=60) as response:
                data = response.read()

            buffer = io.BytesIO(data)

            with tarfile.open(fileobj=buffer, mode="r:gz") as archive:
                for member in archive.getmembers():
                    parts = Path(member.name).parts

                    if not parts:
                        continue

                    relative = Path(*parts[1:]) if len(parts) > 1 else None

                    if relative is None or str(relative) == ".":
                        continue

                    if relative.is_absolute() or ".." in relative.parts:
                        raise RuntimeError(
                            "invalid archive entry: " + member.name
                        )

                    destination = target / relative

                    if member.isdir():
                        destination.mkdir(parents=True, exist_ok=True)
                        continue

                    if not member.isfile():
                        continue

                    destination.parent.mkdir(parents=True, exist_ok=True)
                    source = archive.extractfile(member)

                    if source is None:
                        continue

                    with open(destination, "wb") as stream:
                        shutil.copyfileobj(source, stream)

                    os.chmod(destination, member.mode)

            return url
        except (urllib.error.URLError, urllib.error.HTTPError) as error:
            last_error = error

    raise RuntimeError(
        "cannot download template from " + repo + " (" + ref + "): "
        + str(last_error)
    )


def copy_template(source, target):
    if not looks_like_project(source):
        raise RuntimeError(
            "template is not a MindStack project: " + str(source)
        )

    target.mkdir(parents=True, exist_ok=True)

    for name in TEMPLATE_DIRS:
        src = source / name

        if src.is_dir():
            shutil.copytree(
                src,
                target / name,
                ignore=shutil.ignore_patterns("__pycache__", "*.pyc"),
            )

    for name in TEMPLATE_FILES:
        src = source / name

        if src.is_file():
            destination = target / name
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(src, destination)


def patch_project_files(target, display_name, cmake_name):
    cmake_list = target / "CMakeLists.txt"

    if cmake_list.is_file():
        content = cmake_list.read_text(encoding="utf-8")
        content = re.sub(
            r"\bproject\(mindstack\b",
            "project(" + cmake_name,
            content,
        )
        content = re.sub(
            r"\badd_executable\(mindstack\b",
            "add_executable(" + cmake_name,
            content,
        )
        content = re.sub(
            r"\btarget_link_libraries\(mindstack\b",
            "target_link_libraries(" + cmake_name,
            content,
        )
        content = re.sub(
            r"\btarget_compile_options\(mindstack\b",
            "target_compile_options(" + cmake_name,
            content,
        )

        lines = []
        skip_next_blank = False

        for line in content.splitlines():
            stripped = line.strip()

            if stripped in ("enable_testing()", "add_subdirectory(test)"):
                skip_next_blank = True
                continue

            if skip_next_blank and stripped == "":
                skip_next_blank = False
                continue

            skip_next_blank = False
            lines.append(line)

        content = "\n".join(lines).rstrip() + "\n"
        cmake_list.write_text(content, encoding="utf-8")

    gitignore = target / ".gitignore"

    if gitignore.is_file():
        content = gitignore.read_text(encoding="utf-8")

        if "!logs/.gitkeep" not in content:
            if "logs/*" in content:
                content = content.replace(
                    "logs/*", "logs/*\n!logs/.gitkeep", 1
                )
            else:
                content = content.rstrip("\n") + "\nlogs/*\n!logs/.gitkeep\n"

            gitignore.write_text(content, encoding="utf-8")

    logs_dir = target / "logs"
    logs_dir.mkdir(exist_ok=True)
    (logs_dir / ".gitkeep").touch()

    readme = target / "README.md"
    readme.write_text(
        README_TEMPLATE.format(name=display_name, cmake_name=cmake_name),
        encoding="utf-8",
    )


def command_new(args):
    target = Path(args.directory).resolve()

    if target.exists() and any(target.iterdir()):
        print(
            "target directory already exists and is not empty: " + str(target),
            file=sys.stderr,
        )
        return 1

    display_name = args.name if args.name else target.name
    cmake_name = re.sub(r"[^0-9A-Za-z_]+", "_", display_name).strip("_")

    if not cmake_name:
        cmake_name = "mindstack_app"

    if cmake_name[0].isdigit():
        cmake_name = "app_" + cmake_name

    source = find_local_template(args.template)

    if source is not None:
        copy_template(source, target)
    else:
        repo = args.repo or os.environ.get("MINDSTACK_TEMPLATE_REPO") \
            or DEFAULT_REPO
        ref = args.ref or os.environ.get("MINDSTACK_TEMPLATE_REF") \
            or DEFAULT_REF
        temp_dir = Path(tempfile.mkdtemp(prefix="mindstack_template_"))

        try:
            url = download_template(repo, ref, temp_dir)
            print("template: " + url)
            copy_template(temp_dir, target)
        finally:
            shutil.rmtree(str(temp_dir), ignore_errors=True)

    patch_project_files(target, display_name, cmake_name)

    print("created project: " + display_name)
    print("location: " + str(target))
    print("")
    print("next steps:")
    print("    cd " + str(target))
    print("    cd deps && python3 deps_install.py")
    print("    cd ..")
    print("    cmake -S . -B build")
    print("    cmake --build build -j")
    print("    cd build && ./" + cmake_name)
    return 0


def main():
    parser = argparse.ArgumentParser(description="MindStack scaffold tool")
    subparsers = parser.add_subparsers(dest="command")

    new_parser = subparsers.add_parser(
        "new",
        help="generate a new framework project",
    )
    new_parser.add_argument("directory", help="target project directory")
    new_parser.add_argument(
        "--name",
        default=None,
        help="project name (default: target directory name)",
    )
    new_parser.add_argument(
        "--template",
        default=None,
        help="local MindStack repository path (offline)",
    )
    new_parser.add_argument(
        "--repo",
        default=None,
        help="template git repository url (default: " + DEFAULT_REPO + ")",
    )
    new_parser.add_argument(
        "--ref",
        default=None,
        help="template branch or tag (default: " + DEFAULT_REF + ")",
    )
    new_parser.set_defaults(handler=command_new)

    args = parser.parse_args()

    if not hasattr(args, "handler"):
        parser.print_help()
        return 1

    try:
        return args.handler(args)
    except (ValueError, RuntimeError) as error:
        print("error: " + str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
