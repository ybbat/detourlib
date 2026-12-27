#!/usr/bin/env python3
"""Compare the assembly of dl's detours with hand-written ones, and with a snapshot of the last accepted version.

usage: compare_asm.py [preset ...] [-s scenario ...] [--update]
needs asm-parser, llvm-cxxfilt and llvm-undname on PATH
"""

import argparse
import difflib
import functools
import itertools
import pathlib
import re
import shutil
import subprocess
import sys

presets = ["gcc-linux", "clang-linux", "gcc-mingw", "clang-cl-msvc"]
root = pathlib.Path(__file__).resolve().parent.parent.parent
runtime = root / "bench" / "runtime"

baseline_symbol = re.compile(r"6detourE|^\?detour@")
dl_symbol = re.compile(r"5enterIL[my]\d+E|^\?\?\$enter@|^\?enter@\?\$member_entry@")  # thunk::enter<N> (Itanium or MSVC), MSVC member_entry::enter
no_return = re.compile(r"__stack_chk_fail|_Unwind_Resume|__cxa_throw|__cxa_rethrow|std::terminate|\babort\b")

def cmd(*args):
  result = subprocess.run(args, capture_output=True, text=True, check=False)
  if result.returncode != 0:
    sys.exit(f"{args[0]} failed:\n{result.stderr}")
  return result.stdout


# --- names ---

def reflected_target(name):
  """unqualified name of the function a dl thunk symbol is for, or None"""
  if (i := name.find("LDmfn")) >= 0:  # Itanium: LDmfn, then the target's name as length-prefixed parts (S<n>_ = earlier scope)
    i += 5
    last = None
    while i < len(name) and name[i] != "E":
      if m := re.match(r"N|S[0-9A-Z]*_", name[i:]):
        i += len(m[0])
      elif m := re.match(r"\d+", name[i:]):
        n = int(m[0])
        i += len(m[0])
        last = name[i : i + n]
        i += n
      else:
        break
    return last
  if m := re.search(r"\$Md\?([^@]+)@", name):  # MSVC: $Md, then the target's own mangled name ?name@scope@@...
    return m[1]
  return None


@functools.cache
def demangle(name):
  if "5thunk" in name or "?$thunk@" in name:  # dl's names use reflection mangling, which no demangler reads yet
    part = next((p for p in ("next", "report_current_exception", "enter", "call_guarded", "member_entry", "call") if p in name), "thunk")
    return f"dl::{part}<{reflected_target(name) or '?'}>"
  if name.startswith("?"):
    text = subprocess.run(["llvm-undname", "--no-calling-convention", "--no-return-type", "--no-access-specifier", "--no-member-type", "--no-variable-type", name], capture_output=True, text=True).stdout
  else:
    text = subprocess.run(["llvm-cxxfilt", name], capture_output=True, text=True).stdout
  lines = text.strip().splitlines()
  return lines[-1] if lines else name


mangled = re.compile(r"_Z[\w.$]+|\?[\w?$@]+")  # Itanium (_Z...) and MSVC (?...) names


def demangle_text(text):
  """like c++filt as a filter, but also for MSVC and dl's reflection-mangled names"""
  return mangled.sub(lambda m: demangle(m[0]), text)


def label(symbol):
  target = reflected_target(symbol)
  for_target = f" ({target})" if target else ""
  if m := re.search(r"5enterIL[my](\d+)E", symbol):  # Itanium thunk::enter<N>
    return f"enter<{m[1]}>{for_target}"
  if m := re.match(r"\?\?\$enter@\$0(A@|\d)", symbol):  # MSVC thunk::enter<N>: 0 is A@, 1-10 are 0-9
    return f"enter<{0 if m[1] == 'A@' else int(m[1]) + 1}>{for_target}"
  return "detour" if "detour" in symbol else demangle(symbol)


# --- assembly ---

def functions(asm):
  """mangled name -> lines of each function in a .s file, after asm-parser removed directives and comments"""
  # no -unused_labels: it also drops functions nothing calls (a detour) and some used labels; listing() keeps the used ones
  out = cmd("asm-parser", "-directives", "-comment_only", "-whitespace", "-outputtext", str(asm))
  found = {}
  current = None
  for line in out.splitlines():
    if not line.strip():
      continue
    if m := re.fullmatch(r'"?([^"\s]+)"?:(\s*#.*)?', line):  # an unindented label (clang adds "# @name")
      name = m[1]
      if name.startswith((".L", "$", "L")):  # local label (branch target, landing pad): part of the function
        if current is not None:
          found[current].append(name + ":")
      elif current is not None and re.match(r"\?(catch|dtor)\$\d+@\?0\?", name) and current in name:
        found[current].append("; funclet")  # MSVC's catch handler, a separate function the unwinder calls: keep it with its parent
      elif name.endswith(".cold") and name.removesuffix(".cold") in found:
              current = name.removesuffix(".cold")  # GCC's split-off unlikely code (catch blocks): the rest of the same function
              found[current].append("; cold part")
      else:  # a function or data: starts something new
        current = name
        found[current] = []
      continue
    if current is not None and not line.strip().startswith("."):  # data directives (.string, .long) under a label
      found[current].append(re.sub(r"\s*#.*$", "", line.strip()))  # trailing comments, e.g. clang's "# TAILCALL"
  return found


def listing(asm, pattern):
  """the instructions of every function matching pattern, local labels renumbered, names demangled"""
  lines = []
  for name, body in functions(asm).items():
    if not pattern.search(name):
      continue
    instructions = [l for l in body if not l.endswith(":")]
    used = [l[:-1] for l in body if l.endswith(":") and any(re.search(rf"(?<![\w.$]){re.escape(l[:-1])}(?![\w$])", i) for i in instructions)]
    renamed = {old: f".L{n}" for n, old in enumerate(used, 1)}  # same numbering on both sides
    function = [f"; {label(name)}"]
    for l in body:
      if l.endswith(":"):
        if l[:-1] in renamed:
          function.append(f"{renamed[l[:-1]]}:")
        continue
      for old, new in renamed.items():
        l = re.sub(rf"(?<![\w.$]){re.escape(old)}(?![\w$])", new, l)
      l = demangle_text(re.sub(r'"([^"]*)"', r"\1", l))  # quotes only protect special characters in names
      function.append(re.sub(r"\s+", " ", l))
    hot = reachable(function)
    lines += [l if i in hot or not is_instruction(l) else f"{cold_mark}{l}" for i, l in enumerate(function)]
  return lines


def reachable(lines):
  """indices of the lines that normal control flow reaches from the function's entry; landing pads (catch handlers,
  terminate pads) are only entered by the unwinder, so whatever isn't reached runs only when an exception is thrown"""
  labels = {l[:-1]: i for i, l in enumerate(lines) if l.endswith(":")}
  seen, todo = set(), [1]  # line 0 is the "; name" header
  while todo:
    i = todo.pop()
    if i >= len(lines) or i in seen or lines[i].startswith(";"):
      continue
    seen.add(i)
    words = re.sub(r"^(rex64|rex\.W) ", "", lines[i]).split()
    op, target = words[0] if words else "", words[-1] if len(words) > 1 else ""
    if op in ("ret", "ud2", "int3") or (op == "jmp" and target not in labels):  # return, trap, tail call
      continue
    if op == "call" and no_return.search(lines[i]):  # what follows belongs to a landing pad, not this path
      continue
    if op.startswith("j") and target in labels:
      todo.append(labels[target])
      if op == "jmp":
        continue
    todo.append(i + 1)
  return seen


cold_mark = "! "  # instructions that run only when an exception is thrown


def is_instruction(line):
  return not line.startswith(";") and not line.endswith(":")


def is_hot(line):
  return is_instruction(line) and not line.startswith(cold_mark)


def normalise(line):
  """what may differ between baseline and dl without being a real difference"""
  line = re.sub(r"\b(bench_baseline::original|dl::next<[^>]*>)", "<original>", line)  # both hold the original's address
  return re.sub(r"\bbench_(baseline|dl)::", "", line)  # same variable, different namespace


# --- output ---

def side_by_side(baseline, dl, width=120):
  gap = 2
  column = (width - 2 - gap) // 2

  def cut(text):
    return text if len(text) <= column else text[: column - 1] + "…"

  # line up the parts that match, so one extra line doesn't shift (and highlight) everything after it
  pairs = []
  matcher = difflib.SequenceMatcher(None, [normalise(l) for l in baseline], [normalise(l) for l in dl], autojunk=False)
  for op, a1, a2, b1, b2 in matcher.get_opcodes():
    pairs += itertools.zip_longest(baseline[a1:a2], dl[b1:b2], fillvalue="")

  print(f"  {'baseline':<{column + gap}}dl")
  for a, b in pairs:
    differs = (is_instruction(a) or is_instruction(b)) and normalise(a) != normalise(b)  # labels and headers are context
    print(f"{'\033[33m' if differs else ''}  {cut(a):<{column + gap}}{cut(b)}\033[0m".rstrip())


def compiler_version(preset):
  found = next((root / "build" / preset / "CMakeFiles").glob("*/CMakeCXXCompiler.cmake"), None)
  text = found.read_text() if found else ""
  ident = re.search(r'CMAKE_CXX_COMPILER_ID "([^"]*)"', text)
  version = re.search(r'CMAKE_CXX_COMPILER_VERSION "([^"]*)"', text)
  return f"{ident[1] if ident else '?'} {version[1] if version else '?'}"


def check_snapshot(preset, scenario, dl_asm, update):
  path = runtime / "expected" / preset / f"{scenario}.s"
  header = f"; {compiler_version(preset)}"
  if update:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text("\n".join([header, *dl_asm]) + "\n")
    return "updated"
  if not path.exists():
    return "none yet (run with --update)"
  recorded = path.read_text().splitlines()
  if recorded[1:] == dl_asm:
    return "unchanged"
  note = f" (compiler was {recorded[0][2:]}, now {header[2:]})" if recorded[0] != header else ""
  diff = difflib.unified_diff(recorded[1:], dl_asm, lineterm="", n=1)
  return f"\033[33mCHANGED{note}\033[0m\n" + "\n".join(f"    {line}" for line in list(diff)[2:])


def run(preset, scenarios, update):
  subprocess.run(["cmake", "--build", "--preset", preset, "--target", "dl.bench.runtime"], cwd=root, check=True, stdout=subprocess.DEVNULL)
  objects = root / "build" / preset / "bench" / "runtime" / "CMakeFiles" / "dl.bench.runtime.dir"
  for scenario in scenarios:
    baseline = listing(next((objects / scenario).glob("baseline*.s")), baseline_symbol)
    dl = listing(next((objects / scenario).glob("dl*.s")), dl_symbol)
    if not baseline or not dl:
      sys.exit(f"[{preset}] {scenario}: no {'baseline' if not baseline else 'dl'} function found")
    def count(lines):
      hot, cold = sum(map(is_hot, lines)), sum(map(is_instruction, lines)) - sum(map(is_hot, lines))
      return f"{hot}" + (f" (+{cold} on throw)" if cold else "")
    print(f"\n[{preset}] {scenario}: baseline {count(baseline)}, dl {count(dl)} instructions")
    side_by_side(baseline, dl)
    print(f"  snapshot: {check_snapshot(preset, scenario, dl, update)}")


def main():
  parser = argparse.ArgumentParser(description="compare dl's detours with hand-written ones")
  parser.add_argument("presets", nargs="*", metavar="preset", help=f"one of {', '.join(presets)} (default: every configured one)")
  parser.add_argument("-s", "--scenario", action="append", default=[], help="folder in bench/runtime/ (repeatable)")
  parser.add_argument("--update", action="store_true", help="accept the current dl assembly as the snapshot")
  args = parser.parse_args()

  if missing := [t for t in ("asm-parser", "llvm-cxxfilt", "llvm-undname") if not shutil.which(t)]:
    sys.exit(f"missing tools on PATH: {', '.join(missing)}")
  if unknown := [p for p in args.presets if p not in presets]:
    parser.error(f"unknown preset {', '.join(unknown)} (choose from {', '.join(presets)})")
  scenarios = sorted(s.name for s in runtime.iterdir() if (s / "dl.cpp").is_file())  # from the source tree, not the build
  if unknown := [s for s in args.scenario if s not in scenarios]:
    parser.error(f"unknown scenario {', '.join(unknown)} (choose from {', '.join(scenarios)})")

  for preset in args.presets or [p for p in presets if (root / "build" / p).is_dir()]:
    run(preset, args.scenario or scenarios, args.update)
  return 0


if __name__ == "__main__":
  sys.exit(main())
