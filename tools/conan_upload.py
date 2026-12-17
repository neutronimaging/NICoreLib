"""Upload the NICoreLib Conan packages of one CI job to Cloudsmith (roadmap #D1).

Uploads
  * nicorelib/<version>, latest recipe revision, every binary in the local cache (the shared and the
    static package that build-core.yml created in this job), to <nicorelib-remote>;
  * every host dependency binary of this profile (shared and static NICoreLib) that the remote
    `conancenter` does not have, to <deps-remote>. Which ones these are is checked on every run with
    `conan list` against ConanCenter, so the set follows ConanCenter instead of a fixed list
    (2026-12-16: openblas and armadillo everywhere, libxml2 on macOS, libiconv, xz_utils and libjpeg
    on Linux).

The dependencies go to a remote without retention (nicorelib-release) because they are uploaded once
and would otherwise be the first to be removed by a count-based retention rule on nicorelib-devel.
Binaries already on the server are skipped by `conan upload`.

Usage (from the repository root, with Conan on PATH, after create-package and create-package-static):
    python tools/conan_upload.py <profile> <nicorelib-remote> <deps-remote> [--dry-run]

--dry-run passes --dry-run to `conan upload` (nothing is sent) and prints what would be uploaded.
"""

import json
import subprocess
import sys

CENTER = "conancenter"


def conan_json(*args):
    out = subprocess.run(["conan", *args, "--format=json"], check=True, capture_output=True, text=True).stdout
    return json.loads(out)


def host_dependency_refs(profile, shared):
    """name/version#rrev:package_id of the host dependencies NICoreLib needs with this profile."""
    graph = conan_json("graph", "info", ".", "--profile:all", profile, "-o", f"nicorelib/*:shared={shared}")
    refs = []
    for node in graph["graph"]["nodes"].values():
        if node.get("context") != "host" or node.get("name") in (None, "nicorelib"):
            continue
        if not node.get("package_id") or node.get("binary") == "Skip":
            continue
        refs.append(f"{node['ref']}:{node['package_id']}")
    return refs


def on_conancenter(ref):
    """True if ConanCenter has this exact binary (recipe revision and package id)."""
    result = subprocess.run(["conan", "list", ref, "--remote", CENTER, "--format=json"],
                            capture_output=True, text=True)
    if result.returncode != 0:
        return False
    data = json.loads(result.stdout).get(CENTER, {})
    if "error" in data:
        return False
    for recipe in data.values():
        for revision in recipe.get("revisions", {}).values():
            if revision.get("packages"):
                return True
    return False


def upload(ref, remote, dry):
    print(f"upload {ref} -> {remote}", flush=True)
    subprocess.run(["conan", "upload", ref, "--remote", remote, "--confirm", *dry], check=True)


def main():
    args = [a for a in sys.argv[1:] if a != "--dry-run"]
    if len(args) != 3 or len(sys.argv) - 1 - len(args) > 1:
        sys.exit(__doc__)
    profile, nicorelib_remote, deps_remote = args
    dry = ["--dry-run"] if "--dry-run" in sys.argv[1:] else []

    deps = []
    for shared in ("True", "False"):
        deps += [r for r in host_dependency_refs(profile, shared) if r not in deps]
    missing = [r for r in deps if not on_conancenter(r)]
    print(f"{len(deps)} host dependency binaries, {len(missing)} not on {CENTER}:", flush=True)
    for ref in deps:
        print(f"  {'upload' if ref in missing else 'center'}  {ref}", flush=True)

    # Dependencies first: a consumer that finds the nicorelib binary also finds what it needs.
    for ref in missing:
        upload(ref, deps_remote, dry)
    version = conan_json("inspect", ".")["version"]
    upload(f"nicorelib/{version}#latest:*", nicorelib_remote, dry)


if __name__ == "__main__":
    main()
