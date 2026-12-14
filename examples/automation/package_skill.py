# SPDX-License-Identifier: GPL-3.0-only
"""Package the FileSpacer skill with the same helpers as the PowerShell example."""

from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def main():
    example = Path(__file__).resolve().parent
    root = example.parents[1]
    output = root / "build" / "skills" / "filespacer.zip"
    members = {
        "SKILL.md": example / "filespacer" / "SKILL.md",
        "agents/openai.yaml": example / "filespacer" / "agents" / "openai.yaml",
        "scripts/SpacerDemo.ps1": example / "SpacerDemo.ps1",
        "scripts/SpacerDemo.cs": example / "SpacerDemo.cs",
        "LICENSE": root / "LICENSE",
    }
    # Read the complete allowlist before replacing a previous build.
    contents = {name: path.read_bytes() for name, path in members.items()}
    output.parent.mkdir(parents=True, exist_ok=True)
    with ZipFile(output, "w", compression=ZIP_DEFLATED) as archive:
        for name, data in contents.items():
            archive.writestr("filespacer/" + name, data)
    print(output)


if __name__ == "__main__":
    main()
