#!/usr/bin/env python3
"""First-pass conversion of a Qt Test source file to GoogleTest (README, "Unit tests").

    python tools/qtest2gtest.py <tst_file.cpp> [--write]

Handles the mechanical part only and prints the result (or rewrites the file with --write):
  * test slots `void Class::name()` -> `TEST(Class, name)`; constructor, destructor, class declaration, the
    QTEST_*_MAIN block and the .moc include are removed (they must be empty / trivial; checked below);
  * QCOMPARE -> NICORE_COMPARE, QVERIFY -> ASSERT_TRUE, QVERIFY2(c, m) -> ASSERT_TRUE(c) << m,
    QVERIFY_THROWS_EXCEPTION(T, s) / QVERIFY_EXCEPTION_THROWN(s, T) -> ASSERT_THROW(s, T), QSKIP(m) -> GTEST_SKIP() << m,
    QFAIL(m) -> FAIL() << m, QBENCHMARK { ... } -> NICORE_TIMED("<test>") { ... } (runs once, prints its wall time);
  * Qt includes -> <nicore_test.h>.
It stops with an error when the file uses something that needs a decision (data-driven tests, fixtures
with state or initTestCase/init, private helpers, QString/QDir/..., non-empty constructor). Whatever it prints must
still be reviewed, built and compared with the Qt Test results.
"""
import re
import sys
from pathlib import Path

MANUAL = [r"_data\s*\(", r"\bQFETCH\b", r"\binitTestCase\b", r"\bcleanupTestCase\b",
          r"\bvoid\s+init\s*\(", r"\bvoid\s+cleanup\s*\(", r"\bQString\b", r"\bQDir\b", r"\bQFile\b",
          r"\bQStringList\b", r"\bQExpect", r"\bQTEST_ASSERT", r"\bQTRY_", r"\bQWARN\b", r"\bqWarning\b"]


def split_args(text, start):
    """Arguments of the macro call whose '(' is at text[start]; returns (args, index after ')')."""
    depth, args, cur, i, quote = 0, [], "", start, None
    while i < len(text):
        ch = text[i]
        if quote:
            cur += ch
            if ch == "\\":
                cur += text[i + 1]
                i += 1
            elif ch == quote:
                quote = None
        elif ch in "\"'":
            quote = ch
            cur += ch
        elif ch in "([{":
            depth += 1
            if depth > 1:
                cur += ch
        elif ch in ")]}":
            depth -= 1
            if depth == 0:
                args.append(cur.strip())
                return args, i + 1
            cur += ch
        elif ch == "," and depth == 1:
            args.append(cur.strip())
            cur = ""
        else:
            cur += ch
        i += 1
    raise ValueError("unbalanced parentheses")


def replace_macro(text, name, fn):
    out, pos = "", 0
    for m in re.finditer(rf"\b{name}\s*\(", text):
        if m.start() < pos:
            continue
        args, end = split_args(text, m.end() - 1)
        out += text[pos:m.start()] + fn(args)
        pos = end
    return out + text[pos:]


def body_of(text, signature_end):
    """Function body starting at the first '{' after signature_end; returns (body, index after '}')."""
    start = text.index("{", signature_end)
    depth = 0
    for i in range(start, len(text)):
        if text[i] == "{":
            depth += 1
        elif text[i] == "}":
            depth -= 1
            if depth == 0:
                return text[start + 1:i], i + 1
    raise ValueError("unbalanced braces")


def convert(src):
    code = re.sub(r'^\s*#\s*include\s*[<"]Q[^>"]*[>"].*$', "", src, flags=re.MULTILINE)
    problems = [p for p in MANUAL if re.search(p, code)]
    if problems:
        raise SystemExit(f"needs manual conversion: {', '.join(problems)}")
    cls = re.search(r"class\s+(\w+)\s*:\s*public\s+QObject", src).group(1)
    decl_start = src.index(re.search(r"class\s+\w+\s*:\s*public\s+QObject", src).group(0))
    decl_end = src.index("};", decl_start) + 2
    decl = src[decl_start:decl_end]
    if re.search(r"private\s*:\s*\n\s*\w", decl.split("slots")[-1].split("Q_SLOTS")[-1]):
        raise SystemExit("needs manual conversion: private members or helpers in the test class")
    slots = re.findall(r"^\s*void\s+(\w+)\s*\(\s*\)\s*;", decl, re.MULTILINE)
    head, rest = src[:decl_start], src[decl_end:]
    tests, pos = [], 0
    for m in re.finditer(rf"(?:void\s+)?{cls}::(~?\w+)\s*\(\s*\)", rest):
        if m.start() < pos:
            continue
        name = m.group(1)
        body, pos = body_of(rest, m.end())
        if name in (cls, "~" + cls):
            if re.sub(r"//.*", "", body).strip():
                raise SystemExit(f"needs manual conversion: non-empty {name}()")
            continue
        if name not in slots:
            raise SystemExit(f"needs manual conversion: {name}() is not a test slot")
        tests.append((name, body))
    tests.sort(key=lambda nt: slots.index(nt[0]))   # Qt Test runs the slots in declaration order
    out_head = re.sub(r'^\s*#\s*include\s*[<"]Q[^>"]*[>"]\s*\n', "", head, flags=re.MULTILINE)
    out = "// GoogleTest version of the former Qt Test program (same test names and checks).\n"
    out += "#include <nicore_test.h>\n\n" + out_head.strip() + "\n"
    for name, body in tests:
        body = re.sub(r"\bQBENCHMARK\b", f'NICORE_TIMED("{name}")', body)
        out += f"\nTEST({cls}, {name})\n{{{body.rstrip()}\n}}\n"
    out = replace_macro(out, "QCOMPARE", lambda a: f"NICORE_COMPARE({a[0]}, {a[1]})")
    out = replace_macro(out, "QVERIFY2", lambda a: f"ASSERT_TRUE({a[0]}) << {a[1]}")
    out = replace_macro(out, "QVERIFY_THROWS_EXCEPTION", lambda a: f"ASSERT_THROW({', '.join(a[1:])}, {a[0]})")
    out = replace_macro(out, "QVERIFY_EXCEPTION_THROWN", lambda a: f"ASSERT_THROW({a[0]}, {a[1]})")
    out = replace_macro(out, "QVERIFY", lambda a: f"ASSERT_TRUE({a[0]})")
    out = replace_macro(out, "QSKIP", lambda a: f"GTEST_SKIP() << {a[0]}")
    out = replace_macro(out, "QFAIL", lambda a: f"FAIL() << {a[0]}")
    left = sorted(set(re.findall(r"\bQ[A-Z_]{2,}\w*|\bQ[A-Z]\w+|\bqDebug\b", out)))
    if left:
        raise SystemExit(f"needs manual conversion, Qt left after conversion: {', '.join(left)}")
    return out, cls, [n for n, _ in tests]


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    path = Path(sys.argv[1])
    out, cls, names = convert(path.read_text())
    if "--write" in sys.argv:
        path.write_text(out)
        print(f"{path}: {cls}, {len(names)} tests: {' '.join(names)}", file=sys.stderr)
    else:
        print(out)
