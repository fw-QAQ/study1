#!/usr/bin/env python3
"""用两个进程验证 SQLite 租约任务在异常退出后恢复且不会重复交付。"""

from __future__ import annotations

import argparse
import subprocess
import tempfile
import time
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--fixture-bin", required=True, type=Path)
    args = parser.parse_args()

    with tempfile.TemporaryDirectory(prefix="codefix-sqlite-crash-") as root:
        seeded = subprocess.run(
            [str(args.fixture_bin), "--seed-crash", root],
            text=True,
            capture_output=True,
            check=False,
        )
        if seeded.returncode != 17:
            raise RuntimeError(
                "crash fixture did not exit at the lease boundary\n"
                f"stdout={seeded.stdout}\nstderr={seeded.stderr}"
            )

        time.sleep(0.25)
        recovered = subprocess.run(
            [str(args.fixture_bin), "--recover", root],
            text=True,
            capture_output=True,
            check=False,
        )
        if recovered.returncode != 0:
            raise RuntimeError(
                "recovery fixture failed\n"
                f"stdout={recovered.stdout}\nstderr={recovered.stderr}"
            )
        required = {
            "sqlite_crash_task_recovered=ok",
            "sqlite_crash_duplicate_delivery=ok",
        }
        lines = set(recovered.stdout.splitlines())
        if not required.issubset(lines):
            raise RuntimeError(
                "recovery fixture missed acceptance markers\n"
                f"stdout={recovered.stdout}"
            )

    print("SQLITE_CRASH_RESTART_OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
