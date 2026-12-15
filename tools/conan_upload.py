"""Upload the NICoreLib Conan packages of one CI job to a Conan remote (Cloudsmith, roadmap #D1).

Uploads
  * nicorelib/<version>, latest recipe revision, every binary in the local cache (the shared and the
    static package that build-core.yml created in this job);
  * the binaries of the dependencies that ConanCenter does not provide for NICoreLib's options
    (openblas with a fixed `target`, armadillo with `use_hdf5=False`), as resolved for this profile,
    shared and static. Other dependencies come from ConanCenter and are not uploaded.

Usage (from the repository root, with Conan on PATH, after create-package and create-package-static):
    python tools/conan_upload.py <profile> <remote> [--dry-run]

--dry-run passes --dry-run to `conan upload` (nothing is sent) and prints what would be uploaded.
"""

import json
import subprocess
import sys

# Dependencies whose binaries are built in NICoreLib's CI because of non-default options
OWN_BINARIES = ("openblas", "armadillo")


def conan_json(*args):
    out = subprocess.run(["conan", *args, "--format=json"], check=True, capture_output=True, text=True).stdout
    return json.loads(out)


def dependency_refs(profile, shared):
    """Package references (name/version#rrev:package_id) of OWN_BINARIES in this graph."""
    graph = conan_json("graph", "info", ".", "--profile:all", profile, "-o", f"nicorelib/*:shared={shared}")
    refs = []
    for node in graph["graph"]["nodes"].values():
        if node.get("name") in OWN_BINARIES and node.get("context") == "host":
            refs.append(f"{node['ref']}:{node['package_id']}")
    return refs


def main():
    if len(sys.argv) not in (3, 4) or (len(sys.argv) == 4 and sys.argv[3] != "--dry-run"):
        sys.exit(__doc__)
    profile, remote = sys.argv[1], sys.argv[2]
    dry = ["--dry-run"] if len(sys.argv) == 4 else []

    version = conan_json("inspect", ".")["version"]
    refs = [f"nicorelib/{version}#latest:*"]
    for shared in ("True", "False"):
        refs += [r for r in dependency_refs(profile, shared) if r not in refs]

    for ref in refs:
        print(f"upload {ref} -> {remote}", flush=True)
        subprocess.run(["conan", "upload", ref, "--remote", remote, "--confirm", *dry], check=True)


if __name__ == "__main__":
    main()
