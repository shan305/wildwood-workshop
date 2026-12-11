#!/usr/bin/env python3
"""Count project-maintained source files without traversing dependency directories."""

from collections import defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
EXTENSIONS = {".cpp", ".hpp", ".ts", ".mjs", ".css", ".html", ".sh", ".py"}
DIRECTORIES = (
    "engine/include",
    "engine/src",
    "engine/tools",
    "engine/tests",
    "web/src",
    "web/tests",
    "scripts",
)
STANDALONE = ("CMakeLists.txt", "web/index.html", "web/playwright.config.mjs", "web/vite.config.ts")


def classify(path: Path) -> str:
    parts = path.relative_to(ROOT).parts
    if "tests" in parts or path.name == "playwright.config.mjs":
        return "Tests"
    if parts[0] == "engine":
        return "Engine and content checker"
    if parts[0] == "web":
        return "Browser"
    return "Build and verification tools"


def count(path: Path) -> tuple[int, int]:
    lines = path.read_text(encoding="utf-8").splitlines()
    candidate = 0
    block_comment = False
    for line in lines:
        text = line.strip()
        if not text:
            continue
        if block_comment:
            end = text.find("*/")
            if end < 0:
                continue
            block_comment = False
            text = text[end + 2 :].strip()
        if text.startswith("/*"):
            end = text.find("*/", 2)
            if end < 0:
                block_comment = True
                continue
            text = text[end + 2 :].strip()
        if text and not text.startswith(("//", "# ", "<!--")):
            candidate += 1
    return len(lines), candidate


def main() -> None:
    totals: dict[str, list[int]] = defaultdict(lambda: [0, 0, 0])
    paths = [ROOT / item for item in STANDALONE]
    for directory in DIRECTORIES:
        paths.extend(
            path for path in (ROOT / directory).rglob("*")
            if path.is_file() and path.suffix in EXTENSIONS
        )
    for path in paths:
        physical, code = count(path)
        row = totals[classify(path)]
        row[0] += 1
        row[1] += physical
        row[2] += code
    print(f"{'Category':34s} {'Files':>6s} {'Lines':>8s} {'Code':>8s}")
    for category, (files, physical, code) in sorted(totals.items()):
        print(f"{category:34s} {files:6d} {physical:8d} {code:8d}")
    files, physical, code = map(sum, zip(*totals.values()))
    print(f"{'Total':34s} {files:6d} {physical:8d} {code:8d}")


if __name__ == "__main__":
    main()
