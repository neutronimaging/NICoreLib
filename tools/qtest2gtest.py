#!/usr/bin/env python3
"""First-pass conversion of a Qt Test source file to GoogleTest (README, "Unit tests").

    python tools/qtest2gtest.py <tst_file.cpp> [--write]

Handles the mechanical part only and prints the result (or rewrites the file with --write):
  * test slots `void Class::name()` -> `TEST(Class, name)`; the QTEST_*_MAIN block and the .moc include are removed;
  * a test class with members, helpers or a non-empty constructor becomes a fixture (`TEST_F`): members and helpers
    become protected, the out-of-class definitions stay; init()/cleanup() become SetUp()/TearDown(), empty
    initTestCase()/cleanupTestCase() are dropped; a TestData path
    built from QT_TESTCASE_BUILDDIR becomes nicore::test::dataPath();
  * qDebug() << a << b; -> std::cout << a << " " << b << std::endl;
  * QCOMPARE -> NICORE_COMPARE, QVERIFY -> ASSERT_TRUE, QVERIFY2(c, m) -> ASSERT_TRUE(c) << m,
    QVERIFY_THROWS_EXCEPTION(T, s) / QVERIFY_EXCEPTION_THROWN(s, T) -> ASSERT_THROW(s, T), QSKIP(m) -> GTEST_SKIP() << m,
    QFAIL(m) -> FAIL() << m, QBENCHMARK { ... } -> NICORE_TIMED("<test>") { ... } (runs once, prints its wall time);
  * Qt includes -> <nicore_test.h>.
It stops with an error when the file uses something that needs a decision (data-driven tests,
non-empty initTestCase/cleanupTestCase, QString/QDir/QFile, qWarning, ...) or when Qt is left after the conversion. Whatever it prints must
still be reviewed, built and compared with the Qt Test results.
"""
import re
import sys
from pathlib import Path

MANUAL = [r"_data\s*\(", r"\bQFETCH\b",
          r"\bQString\b", r"\bQDir\b", r"\bQFile\b",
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


def definition_end(text, sig_end):
    """Index after the body of a function whose parameter list ends at sig_end (skips a constructor's
    initializer list, which may contain braces)."""
    i = sig_end
    while text[i].isspace():
        i += 1
    if text[i] == ":":                      # initializer list: name(...) or name{...}, comma separated
        i += 1
        while True:
            while text[i].isspace() or text[i] == ",":
                i += 1
            if text[i] == "{":              # body starts
                break
            while text[i] not in "({":
                i += 1
            _, i = split_args(text, i)
    _, end = body_of(text, i)
    return text.index("{", i), end


def strip_qt_main(text):
    text = re.sub(r"#ifdef __APPLE__\s*\n(?:(?!#endif).)*QTEST_\w*MAIN(?:(?!#endif).)*#endif[^\n]*\n?", "", text,
                  flags=re.S)
    text = re.sub(r"^\s*QTEST_\w*MAIN\s*\(\s*\w+\s*\)\s*;?\s*$", "", text, flags=re.MULTILINE)
    return re.sub(r'^\s*#\s*include\s*"[^"]*\.moc"\s*$', "", text, flags=re.MULTILINE)


def convert_qdebug(text):
    """qDebug() << a << b;  ->  std::cout << a << " " << b << std::endl;  (qDebug separates items by spaces)."""
    def one(m):
        args, end = m.group(1), None
        items = [s.strip() for s in re.split(r"<<(?=(?:[^\"]*\"[^\"]*\")*[^\"]*$)", args) if s.strip()]
        return "std::cout << " + ' << " " << '.join(items) + " << std::endl;"
    return re.sub(r"\bqDebug\s*\(\s*\)\s*<<(.*?);", one, text, flags=re.S)


def convert(src):
    code = re.sub(r'^\s*#\s*include\s*[<"]Q[^>"]*[>"].*$', "", src, flags=re.MULTILINE)
    problems = [p for p in MANUAL if re.search(p, code)]
    if problems:
        raise SystemExit(f"needs manual conversion: {', '.join(problems)}")
    m = re.search(r"class\s+(\w+)\s*:\s*public\s+QObject", src)
    cls = m.group(1)
    decl_start = m.start()
    decl_end = src.index("};", decl_start) + 2
    decl = src[decl_start:decl_end]

    # Class declaration: slot declarations are collected and dropped; everything else stays (fixture members)
    slots, kept, section = [], [], "normal"
    for line in decl.splitlines()[2:-1]:   # without "class X : public QObject", "{" and "};"
        s = line.strip()
        if re.match(r"(public|private|protected)\s*(Q_SLOTS|slots)\s*:", s):
            section = "slots"
        elif re.match(r"(public|private|protected)\s*:", s):
            section = "normal"
            kept.append("protected:")
        elif s == "Q_OBJECT" or not s:
            continue
        elif section == "slots" and re.match(r"void\s+\w+\s*\(\s*\)\s*;", s):
            slots.append(re.match(r"void\s+(\w+)", s).group(1))
        elif section == "slots" and s.startswith("//"):
            kept.append(line)
        else:
            kept.append(line)
    hooks = {"init": "SetUp", "cleanup": "TearDown"}
    for qt, gt in hooks.items():           # Qt's per-test init()/cleanup() become SetUp()/TearDown()
        if qt in slots:
            slots.remove(qt)
            kept += ["protected:", f"    void {qt}();", f"    void {gt}() override {{ {qt}(); }}"]

    head, rest = src[:decl_start], strip_qt_main(src[decl_end:])
    tests, pieces, pos = {}, [], 0
    has_state = any(not re.match(r"\s*(protected:|~?" + cls + r"\s*\(\s*\)\s*;|//)", l) for l in kept)
    for m in re.finditer(rf"^[^\n;{{}}]*?\b{cls}::(~?\w+)\s*\(", rest, re.MULTILINE):
        if m.start() < pos:
            continue
        name = m.group(1)
        _, sig_end = split_args(rest, m.end() - 1)
        body_start, end = definition_end(rest, sig_end)
        pieces.append(rest[pos:m.start()])
        if name in slots:
            tests[name] = rest[body_start + 1:end - 1]
        else:
            text = rest[m.start():end]
            empty_special = name in (cls, "~" + cls) and not re.sub(r"//.*", "", rest[body_start + 1:end - 1]).strip()
            if name in (cls, "~" + cls) and not empty_special:
                has_state = True
            pieces.append(("special", text) if empty_special else text)
        pos = end
    pieces.append(rest[pos:])
    for hook in ("initTestCase", "cleanupTestCase"):   # once-per-program hooks: only empty ones are handled
        if hook in tests:
            if re.sub(r"//[^\n]*", "", tests.pop(hook)).strip():
                raise SystemExit(f"needs manual conversion: non-empty {hook}() (SetUpTestSuite/TearDownTestSuite)")
            slots.remove(hook)
    missing = [s for s in slots if s not in tests]
    if missing:
        raise SystemExit(f"needs manual conversion: no definition for {', '.join(missing)}")
    names = [s for s in slots]   # Qt Test runs the slots in declaration order

    # Empty constructor/destructor: kept with the fixture class, dropped without it
    pieces = [(p[1] if has_state else "") if isinstance(p, tuple) else p for p in pieces]
    out_head = re.sub(r'^\s*#\s*include\s*[<"]Q[^>"]*[>"]\s*\n', "", head, flags=re.MULTILINE)
    out = "// GoogleTest version of the former Qt Test program (same test names and checks).\n"
    out += "#include <nicore_test.h>\n\n" + out_head.strip() + "\n"
    macro = "TEST"
    if has_state:
        macro = "TEST_F"
        out += ("\n// Fixture: Qt Test built one object for all test functions; GoogleTest builds the fixture (and runs its\n"
                "// constructor) for every test.\n")
        kept = [l for i, l in enumerate(kept) if not (l == "protected:" and "protected:" in kept[i + 1:i + 2])]
        kept = kept[1:] if kept and kept[0] == "protected:" else kept
        out += f"class {cls} : public ::testing::Test\n{{\nprotected:\n" + "\n".join(kept) + "\n};\n"
        out += "".join(pieces).rstrip() + "\n"
    elif "".join(pieces).strip():
        out += "".join(p for p in pieces if p.strip()).rstrip() + "\n"
    for name in names:
        body = re.sub(r"\bQBENCHMARK\b", f'NICORE_TIMED("{name}")', tests[name])
        out += f"\n{macro}({cls}, {name})\n{{{body.rstrip()}\n}}\n"
    # TestData path relative to the Qt build folder -> nicore::test::dataPath()
    out = re.sub(r"(\w+)\s*=\s*QT_TESTCASE_BUILDDIR\s*;\s*(?:#ifdef __APPLE__.*?#endif|\1\s*=\s*\1\s*\+\s*\"[./]*TestData/\"\s*;)",
                 r"\1 = nicore::test::dataPath();", out, flags=re.S)
    out = convert_qdebug(out)
    out = re.sub(r"\bqAbs\s*\(", "std::abs(", out)   # Qt's qAbs/qMin/qMax -> std::abs/min/max
    out = re.sub(r"\bqMin\s*\(", "std::min(", out)
    out = re.sub(r"\bqMax\s*\(", "std::max(", out)
    if re.search(r"std::(min|max)\(", out) and "<algorithm>" not in out:
        out = out.replace("#include <nicore_test.h>\n", "#include <nicore_test.h>\n\n#include <algorithm>\n", 1)
    if "std::abs(" in out and "<cmath>" not in out:
        out = out.replace("#include <nicore_test.h>\n", "#include <nicore_test.h>\n\n#include <cmath>\n", 1)
    out = replace_macro(out, "QCOMPARE", lambda a: f"NICORE_COMPARE({a[0]}, {a[1]})")
    out = replace_macro(out, "QVERIFY2", lambda a: f"ASSERT_TRUE({a[0]}) << {a[1]}")
    out = replace_macro(out, "QVERIFY_THROWS_EXCEPTION", lambda a: f"ASSERT_THROW({', '.join(a[1:])}, {a[0]})")
    out = replace_macro(out, "QVERIFY_EXCEPTION_THROWN", lambda a: f"ASSERT_THROW({a[0]}, {a[1]})")
    out = replace_macro(out, "QVERIFY", lambda a: f"ASSERT_TRUE({a[0]})")
    out = replace_macro(out, "QSKIP", lambda a: f"GTEST_SKIP() << {a[0]}")
    out = replace_macro(out, "QFAIL", lambda a: f"FAIL() << {a[0]}")
    if "std::cout" in out and "<iostream>" not in out:
        out = out.replace("#include <nicore_test.h>\n", "#include <nicore_test.h>\n\n#include <iostream>\n", 1)
    code_only = re.sub(r"/\*.*?\*/", "", re.sub(r"//[^\n]*", "", out), flags=re.S)   # Qt names in comments are fine
    left = sorted(set(re.findall(r"\bQ[A-Z_]{2,}\w*|\bQ[A-Z]\w+|\bqDebug\b|\bQT_\w+", code_only)))
    # Qt's lowercase functions (qFuzzyCompare, qRound, ...) unless the file defines a function of that name itself
    defined = set(re.findall(r"\b(?:bool|int|double|float|void|auto|size_t)\s+(q[A-Z]\w*)\s*\(", code_only))
    left += sorted(set(re.findall(r"\b(q[A-Z]\w*)\s*\(", code_only)) - defined)
    if left:
        raise SystemExit(f"needs manual conversion, Qt left after conversion: {', '.join(left)}")
    out = re.sub(r"\n{3,}", "\n\n", out)
    return out, cls, names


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
