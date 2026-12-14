# SPDX-License-Identifier: GPL-3.0-only
"""Build the downloadable skill or verify it against the example sources."""

import argparse
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check the ZIP without replacing it")
    args = parser.parse_args()
    example = Path(__file__).resolve().parent
    output = example / "filespacer.zip"
    members = {
        "SKILL.md": example / "filespacer" / "SKILL.md",
        "agents/openai.yaml": example / "filespacer" / "agents" / "openai.yaml",
        "scripts/SpacerDemo.ps1": example / "SpacerDemo.ps1",
        "scripts/SpacerDemo.cs": example / "SpacerDemo.cs",
        "LICENSE": example.parents[1] / "LICENSE",
    }
    # Keep Windows helpers byte-identical across LF and CRLF checkouts.
    contents = {}
    for name, path in members.items():
        text = path.read_text(encoding="utf-8")
        if name.startswith("scripts/"):
            text = text.replace("\n", "\r\n")
        contents["filespacer/" + name] = text.encode("utf-8")

    if not args.check:
        with ZipFile(output, "w") as archive:
            for name, data in contents.items():
                entry = ZipInfo(name)
                entry.create_system = 3
                entry.external_attr = 0o100644 << 16
                archive.writestr(entry, data, compress_type=ZIP_DEFLATED)

    with ZipFile(output) as archive:
        if sorted(archive.namelist()) != sorted(contents):
            raise SystemExit("Unexpected skill archive contents")
        for name, data in contents.items():
            if archive.read(name) != data:
                raise SystemExit(f"Outdated skill archive member: {name}")
    print(output)


if __name__ == "__main__":
    main()
