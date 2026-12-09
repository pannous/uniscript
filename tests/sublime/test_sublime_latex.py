#!/usr/bin/env python3
"""The Sublime commands LaTeX → Unicode and LaTeX → Uniscript against the real binary: python3 tests/sublime/test_sublime_latex.py"""
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "sublime" / "Uniscript"))
from uniscript_cli import convert  # noqa: E402


def expect(actual, expected):
    assert actual == expected, "{!r} != {!r}".format(actual, expected)


expect(convert("\\(\\lambda(x:A).\\ t(x)\\) Function construction", latex=True), ("λ(x:A). t(x) Function construction", []))
expect(convert("\\(\\Pi(x:A).\\ B(x)\\)", latex=True, reverse=True), ("\\:Pi(x:A). B(x)", []))
expect(convert("\\foo\n", latex=True), ("\\foo\n", ["uniscript: no Unicode for the LaTeX command \\foo at byte 0"]))
print("OK")
