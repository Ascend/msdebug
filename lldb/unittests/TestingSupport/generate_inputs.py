# Part of the LLVM Project, under the Apache License v2.0 with LLVM Exceptions.
# See https://llvm.org/LICENSE.txt for license information.
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

import argparse
from pathlib import Path
import subprocess
import tempfile


OBJECT_FORMATS = {".so": "ELF", ".exe": "COFF"}


def main():
    parser = argparse.ArgumentParser(description="Generate LLDB unit test inputs")
    parser.add_argument("--yaml2obj", required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    parser.add_argument("--offset-source", help="ELF input to embed in offset-test.bin")
    parser.add_argument("sources", type=Path, nargs="+")
    args = parser.parse_args()

    args.output_dir.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=args.output_dir) as temp:
        staging = Path(temp)
        for source in args.sources:
            output = staging / source.stem
            # Add LLVM's tag at conversion time so the inputs are standard YAML.
            header = f"--- !{OBJECT_FORMATS[output.suffix]}\n".encode("ascii")
            subprocess.run(
                [args.yaml2obj, "-o", str(output)],
                input=header + source.read_bytes(),
                check=True,
            )

        if args.offset_source:
            elf = (staging / args.offset_source).read_bytes()
            padded = bytes(1024) + elf + bytes(16)
            (staging / "offset-test.bin").write_bytes(padded)

        for output in staging.iterdir():
            output.replace(args.output_dir / output.name)


if __name__ == "__main__":
    main()
