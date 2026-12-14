"""Check changed source lines and validate changed GitHub Actions workflows."""

import re
import subprocess
import sys
from pathlib import Path


SOURCE_EXTENSIONS = {".cpp", ".h", ".hpp", ".hlsl", ".hlsli"}
MOJIBAKE = re.compile(r"\ufffd|[縺繧繝][\u0080-\uffff].*[縺繧繝][\u0080-\uffff]")
HUNK = re.compile(rb"^@@ -\d+(?:,\d+)? \+(\d+)(?:,\d+)? @@")


def git_diff(base, *args):
    return subprocess.check_output(
        ["git", "--literal-pathspecs", "diff", "--no-ext-diff", "--no-textconv",
         "--no-renames", *args, base, "HEAD"]
    )


def added_lines(base, path):
    patch = subprocess.check_output(
        ["git", "--literal-pathspecs", "diff", "--no-ext-diff", "--no-textconv",
         "--no-renames", "--text", "--unified=0", base, "HEAD", "--", path]
    )
    line_number = None
    for line in patch.split(b"\n"):
        hunk = HUNK.match(line)
        if hunk:
            line_number = int(hunk[1])
        elif line_number is not None and line.startswith(b"+"):
            yield line_number
            line_number += 1
        elif line_number is not None and line.startswith(b" "):
            line_number += 1


def annotate(level, path, line_number, message):
    escaped_path = (path.replace("%", "%25").replace("\r", "%0D")
                    .replace("\n", "%0A").replace(",", "%2C").replace(":", "%3A"))
    print(f"::{level} file={escaped_path},line={line_number}::{message}", flush=True)


def main(base):
    changed = git_diff(base, "--name-only", "--diff-filter=AM", "-z")
    workflows = []
    failed = False
    for name in changed.decode("utf-8").split("\0"):
        path = Path(name)
        is_workflow = (path.parent == Path(".github/workflows")
                       and path.suffix in {".yml", ".yaml"})
        is_source = (path.is_relative_to("project") and not path.is_relative_to("project/externals")
                     and path.suffix.lower() in SOURCE_EXTENSIONS)
        if not (is_workflow or is_source):
            continue

        data = path.read_bytes()
        try:
            lines = data.decode("utf-8-sig").split("\n")
        except UnicodeDecodeError as error:
            annotate("error", name, data.count(b"\n", 0, error.start) + 1, "Invalid UTF-8.")
            failed = True
            continue

        for number in added_lines(base, name):
            line = lines[number - 1].removesuffix("\r")
            indent = line[:len(line) - len(line.lstrip(" \t"))]
            if " " in indent and "\t" in indent:
                annotate("error", name, number, "Indentation mixes tabs and spaces.")
                failed = True
            if line.endswith((" ", "\t")):
                annotate("error", name, number, "Trailing whitespace.")
                failed = True
            if MOJIBAKE.search(line):
                annotate("warning", name, number, "Possible mojibake. Check the original text.")

        if is_workflow:
            workflows.append(name)

    if workflows:
        result = subprocess.run(
            ["docker", "run", "--rm", "--volume", f"{Path.cwd()}:/repo:ro",
             "--workdir", "/repo", "rhysd/actionlint:1.7.11", "-shellcheck=", *workflows],
            check=False,
        )
        failed |= result.returncode != 0

    return int(failed)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1]))
