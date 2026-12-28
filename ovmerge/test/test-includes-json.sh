#!/bin/sh
#
# Check that --json-includes reports the same include hierarchy as -i.
#
# ovmerge has no test suite yet; this is a standalone check with no
# dependencies beyond python3, which ovmerge already needs.

set -e

script_dir=$(cd "$(dirname "$0")" && pwd)
ovmerge="$script_dir/../ovmerge"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

die() {
    echo "FAIL: $*" >&2
    exit 1
}

# A small tree: top -> mid -> base, and a diamond where two branches
# include the same file, so the JSON has to keep both occurrences.
cat > "$tmp/base.dtsi" <<'EOF'
/ { base_node { value = <1>; }; };
EOF

cat > "$tmp/mid.dtsi" <<'EOF'
/include/ "base.dtsi"
/ { mid_node { value = <2>; }; };
EOF

cat > "$tmp/side.dtsi" <<'EOF'
/include/ "base.dtsi"
/ { side_node { value = <3>; }; };
EOF

cat > "$tmp/top.dts" <<'EOF'
/dts-v1/;
/include/ "mid.dtsi"
/include/ "side.dtsi"
/ { model = "includes-json test"; };
EOF

plain=$(python3 "$ovmerge" -i "$tmp/top.dts")
json=$(python3 "$ovmerge" --json-includes "$tmp/top.dts")

# The plain listing is the reference: one path per line, 4 spaces per level.
printf '%s\n' "$plain" | python3 -c '
import json, sys

expected = []
for line in sys.stdin.read().splitlines():
    if not line.strip():
        continue
    indent = len(line) - len(line.lstrip(" "))
    if indent % 4:
        raise SystemExit("bad indent in -i output: %r" % line)
    expected.append((indent // 4, line.strip()))

actual = []

def walk(nodes, depth):
    for node in nodes:
        actual.append((depth, node["file"]))
        walk(node["includes"], depth + 1)

walk(json.loads(sys.argv[1]), 0)

if actual != expected:
    raise SystemExit("JSON tree does not match -i output:\n"
                     "  -i:   %r\n  json: %r" % (expected, actual))
# top, mid, base, side, base - the diamond must keep both copies of base.dtsi.
if len(expected) != 5:
    raise SystemExit("expected 5 include entries, got %d: %r" % (len(expected), expected))
if [d for d, _ in expected] != [0, 1, 2, 1, 2]:
    raise SystemExit("unexpected depths in -i output: %r" % (expected,))
if expected[2][1] != expected[4][1]:
    raise SystemExit("expected the same file twice in the diamond: %r" % (expected,))
' "$json"

echo "check --json-includes matches -i"
echo "PASS"
