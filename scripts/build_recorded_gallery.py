#!/usr/bin/env python3
from __future__ import annotations

import argparse
import json
import os
import shutil
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
WEB_ROOT = ROOT / "web" / "gallery"
OUTPUT_ROOT = ROOT / "portfolio"


def load_manifest(algo_root: Path) -> dict:
    manifest_path = algo_root / "examples" / "manifest.json"
    if manifest_path.exists():
        return json.loads(manifest_path.read_text())

    catalog = json.loads(
        (algo_root / "lib" / "catalog" / "snippets.json").read_text()
    )
    entries = {entry["path"]: entry for entry in catalog}
    examples = []
    for source in sorted(
        (algo_root / "examples" / "templates").glob("*/main.cpp")
    ):
        header = source.read_text(errors="ignore").splitlines()[:4]
        catalog_line = next(
            (line for line in header if line.startswith("// Catalog entry: ")),
            "",
        )
        path = catalog_line.removeprefix("// Catalog entry: ")
        if not path or path not in entries:
            continue
        entry = entries[path]
        examples.append({
            "name": source.parent.name,
            "path": path,
            "description": entry.get("description", source.parent.name),
            "visualization": entry.get("visualization", {}).get(
                "status", "manual"
            ),
            "requirements": ["portable C++17"],
            "source": f"templates/{source.parent.name}/main.cpp",
        })
    return {"version": 1, "examples": examples}


def parse_arguments() -> argparse.Namespace:
    parser = argparse.ArgumentParser()
    parser.add_argument("--algo-root", type=Path, required=True)
    parser.add_argument("--examples", default="")
    parser.add_argument("--compiler", default="g++")
    parser.add_argument("--viewer-dir", type=Path, default=ROOT / "out")
    return parser.parse_args()


def compile_and_record(
    example: dict,
    algo_root: Path,
    compiler: str,
    executable: Path,
    destination: Path,
) -> None:
    source = algo_root / "examples" / example["source"]
    subprocess.run(
        [
            compiler,
            "-std=c++17",
            "-DEDULCNI_ENABLED=1",
            "-include",
            "edulcni/bootstrap.hpp",
            f"-I{ROOT / 'include'}",
            str(source),
            str(ROOT / "lib" / "libedulcni.a"),
            "-pthread",
            "-o",
            str(executable),
        ],
        check=True,
    )
    environment = os.environ.copy()
    environment["EDULCNI_RECORDING"] = str(destination)
    subprocess.run(
        [str(executable)],
        cwd=source.parent,
        env=environment,
        check=True,
    )


def main() -> None:
    arguments = parse_arguments()
    algo_root = arguments.algo_root.resolve()
    manifest = load_manifest(algo_root)
    selected = {
        name for name in arguments.examples.split(",") if name
    }
    examples = [
        example for example in manifest["examples"]
        if not selected or example["name"] in selected
    ]
    missing = selected - {example["name"] for example in examples}
    if missing:
        raise SystemExit(f"Unknown examples: {', '.join(sorted(missing))}")

    if OUTPUT_ROOT.exists():
        shutil.rmtree(OUTPUT_ROOT)
    shutil.copytree(WEB_ROOT, OUTPUT_ROOT)
    (OUTPUT_ROOT / "example.html").unlink()
    assets = OUTPUT_ROOT / "assets"
    assets.mkdir()
    for filename in ("edulcni-viewer.js", "edulcni-viewer.wasm"):
        source = arguments.viewer_dir / filename
        if not source.exists():
            raise SystemExit(f"Missing Wasm viewer asset: {source}")
        shutil.copy2(source, assets / filename)

    public_examples = []
    template = (WEB_ROOT / "example.html").read_text()
    with tempfile.TemporaryDirectory(prefix="edulcni-gallery-") as temp:
        executable = Path(temp) / "example"
        for example in examples:
            print(f"recording {example['name']}...", flush=True)
            destination = OUTPUT_ROOT / "examples" / example["name"]
            destination.mkdir(parents=True)
            try:
                compile_and_record(
                    example,
                    algo_root,
                    arguments.compiler,
                    executable,
                    destination / "recording.edulcni",
                )
            except subprocess.CalledProcessError:
                requirements = example.get(
                    "requirements", ["portable C++17"]
                )
                if requirements == ["portable C++17"]:
                    raise
                print(
                    f"skipping {example['name']} "
                    f"(requires {', '.join(requirements)})",
                    flush=True,
                )
                shutil.rmtree(destination)
                continue
            source = algo_root / "examples" / example["source"]
            shutil.copy2(source, destination / "main.cpp")
            library_url = (
                "https://kik0s.github.io/algo/"
                f"#{example['path'].replace('/', '%2F')}"
            )
            title = example["name"].replace("_", " ").title()
            page = template.replace("{{TITLE}}", title).replace(
                "{{LIBRARY_URL}}", library_url
            )
            (destination / "index.html").write_text(page)
            public_examples.append({
                **example,
                "library": library_url,
                "demo": f"./examples/{example['name']}/",
            })

    (OUTPUT_ROOT / "manifest.json").write_text(
        json.dumps(
            {"version": 1, "examples": public_examples},
            indent=2,
        )
        + "\n"
    )
    print(f"built {len(public_examples)} recorded examples")


if __name__ == "__main__":
    main()
