#!/usr/bin/env python3
"""Generate an SPDX 2.3 inventory of pinned FetchContent and GitHub Actions refs."""
from __future__ import annotations
import hashlib
import json
import pathlib
import re
import sys
from datetime import datetime, timezone

root = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else ".").resolve()
cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
deps = []
blocks = re.findall(r"FetchContent_Declare\s*\(\s*([A-Za-z0-9_]+)(.*?)\)", cmake, re.S)
for name, block in blocks:
    repo = re.search(r"GIT_REPOSITORY\s+(https://github\.com/[^\s]+)", block)
    tag = re.search(r"GIT_TAG\s+([0-9a-f]{40})", block)
    if not repo or not tag:
        continue
    url = repo.group(1).removesuffix(".git")
    owner_repo = url.split("github.com/", 1)[1]
    deps.append((name, tag.group(1), url, f"pkg:github/{owner_repo}@{tag.group(1)}"))

for workflow in sorted((root / ".github" / "workflows").glob("*.yml")):
    text = workflow.read_text(encoding="utf-8")
    for owner_repo, ref in re.findall(r"^\s*uses:\s*([A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+)@([0-9a-f]{40})", text, re.M):
        name = f"action:{owner_repo}"
        deps.append((name, ref, f"https://github.com/{owner_repo}", f"pkg:github/{owner_repo}@{ref}"))

packages = []
for name, version, download, purl in sorted(set(deps)):
    package_id = "SPDXRef-Package-" + hashlib.sha256((name + version).encode()).hexdigest()[:16]
    packages.append({
        "name": name,
        "SPDXID": package_id,
        "versionInfo": version,
        "supplier": "NOASSERTION",
        "downloadLocation": download,
        "filesAnalyzed": False,
        "externalRefs": [{
            "referenceCategory": "PACKAGE-MANAGER",
            "referenceType": "purl",
            "referenceLocator": purl
        }]
    })
if not packages:
    raise SystemExit("No pinned dependencies/actions were extracted; refusing to emit an empty SBOM")

document = {
    "spdxVersion": "SPDX-2.3",
    "dataLicense": "CC0-1.0",
    "SPDXID": "SPDXRef-DOCUMENT",
    "name": "TRACELOOM pinned external dependencies",
    "documentNamespace": "https://spdx.org/spdxdocs/traceloom-" + hashlib.sha256(json.dumps(packages, sort_keys=True).encode()).hexdigest(),
    "creationInfo": {
        "creators": ["Tool: traceloom-sbom-generator"],
        "created": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    },
    "packages": packages
}
output = root / "traceloom.spdx.json"
output.write_text(json.dumps(document, indent=2) + "\n", encoding="utf-8")
print(f"Generated SPDX 2.3 inventory with {len(packages)} pinned dependency/action refs: {output}")
