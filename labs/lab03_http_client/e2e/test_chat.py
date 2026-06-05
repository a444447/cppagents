"""End-to-end smoke test: invoke lab03_chat_demo against the real DeepSeek API.

Skipped automatically when DEEPSEEK_API_KEY is not set, so CI without
secrets passes cleanly. The test binary path is passed in via the
LAB03_CHAT_DEMO env var (set by CMake/ctest).
"""
import os
import subprocess

import pytest


@pytest.mark.skipif(
    not os.environ.get("DEEPSEEK_API_KEY"),
    reason="DEEPSEEK_API_KEY not set; skipping live API test",
)
def test_chat_demo_returns_some_text():
    binary = os.environ.get("LAB03_CHAT_DEMO")
    assert binary, "LAB03_CHAT_DEMO env var must point at the built demo binary"

    proc = subprocess.run(
        [binary],
        input="Say the single word 'hello' and nothing else.\n",
        capture_output=True,
        text=True,
        timeout=60,
        env={**os.environ},
    )
    assert proc.returncode == 0, f"demo failed: stderr={proc.stderr!r}"
    assert proc.stdout.strip(), "expected non-empty assistant reply"
