#!/usr/bin/env bash
# Development data image only. No loader, system metadata or installation.
set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd -P)
evo=$(cd "${1:?Pass the EVO checkout directory}" && pwd -P)
build=$(cd "${2:?Pass a verified build directory}" && pwd -P)
tool="$evo/.deps/MkPFS"
image=sha256:e8e3130a2d0a1d630c6e834f54e5569b43b721403fc52a4792ec582d9abf3f66
test "$(git -C "$tool" rev-parse HEAD)" = 6cb8313dfe0c988ac52617794553f343243d3a56
test "$(git -C "$evo" rev-parse HEAD)" = e94b9306f3a18f4aef6369e80f11644ea7f53992
git -C "$tool" diff --exit-code HEAD -- mkpfs
git -C "$evo" diff --exit-code HEAD -- COPYRIGHT.md LICENSE projects/evoplayer/NOTICE
test -f "$build/application.sha256"
test "$(dirname "$build")" = "$root/.local/native"
test "$(df -Pk "$root" | awk 'END {print $4}')" -gt 524288
out=$(mktemp -d "$root/.local/native/exfat.XXXXXXXX")
echo "Development output: $out"
docker run --rm --pull=never --network=none --read-only --user "$(id -u):$(id -g)" \
    --tmpfs /tmp:rw,nosuid,size=384m --mount "type=bind,src=$evo,dst=/workspace,readonly" \
    --mount "type=bind,src=$root/THIRD_PARTY_NOTICES.md,dst=/notices.md,readonly" \
    --mount "type=bind,src=$build,dst=/out,readonly" \
    --mount "type=bind,src=$out,dst=/result" -w /workspace/.deps/MkPFS -i "$image" \
    bash -seu <<'PACK' 2>&1 | tee "$out/package.log"
set -o pipefail
export PYTHONDONTWRITEBYTECODE=1 TZ=UTC
mk=(/workspace/.deps/MkPFS/.venv-linux/bin/python -m mkpfs)
stage=/tmp/stage
artifact=/result/Home-Netflix-PS5.exfat
sha256sum --strict -c /out/application.sha256
mkdir -p "$stage"/{media,licenses}
cp /out/Home-Netflix-PS5.elf "$stage/"
cp /out/check.mp4 "$stage/media/"
cp /workspace/{LICENSE,COPYRIGHT.md,projects/evoplayer/NOTICE} /out/Inter-LICENSE.txt "$stage/licenses/"
cp /notices.md "$stage/licenses/THIRD_PARTY_NOTICES.md"
llvm-readelf -h -d "$stage/Home-Netflix-PS5.elf" > /result/elf-info.txt
python3 - <<'PY'
from pathlib import Path
import hashlib, json, re
root = Path('/tmp/stage')
def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()
files = {p.relative_to(root).as_posix():digest(p) for p in root.rglob('*') if p.is_file()}
assert len(files) == 7
expected = {Path(path).name:sha for sha,path in
            (line.split() for line in Path('/out/application.sha256').read_text().splitlines())}
assert len(expected) == 3
for key in ('Home-Netflix-PS5.elf','media/check.mp4','licenses/Inter-LICENSE.txt'):
    assert files[key] == expected[Path(key).name]
deps = sorted(re.findall(r'Shared library: \[([^\]]+)\]',Path('/result/elf-info.txt').read_text()))
assert deps and 'libSceAudioOut.sprx' in deps
manifest = dict(name='Home-Netflix-PS5',profile='development-data-only',
                executable='Home-Netflix-PS5.elf',file_sha256=files,needed=deps)
(root/'manifest.json').write_text(json.dumps(manifest,sort_keys=True,indent=2)+'\n')
PY
cp "$stage/manifest.json" /result/
find "$stage" -exec touch -t 202612190000.00 {} +
for target in "$artifact" /tmp/repeat.exfat; do
    "${mk[@]}" pack exfat --no-progress --cluster-size 65536 "$stage" "$target"
    "${mk[@]}" verify --format exfat --source-dir "$stage" "$target"
    sha256sum "$target"
done
"${mk[@]}" unpack "$artifact" /tmp/readback --format exfat --no-progress
diff -qr "$stage" /tmp/readback
python3 - <<'PY'
from pathlib import Path
p = Path('/result/Home-Netflix-PS5.exfat')
with p.open('rb') as f:
    header = f.read(512)
assert header[3:11] == b'EXFAT   '
assert p.stat().st_size == int.from_bytes(header[72:80],'little') << header[108]
assert 1 << (header[108]+header[109]) == 65536
print('Verified size:',p.stat().st_size,'bytes')
PY
cmp "$artifact" /tmp/repeat.exfat
(cd /result && sha256sum Home-Netflix-PS5.exfat manifest.json > SHA256SUMS)
echo "PASS: development data image, byte comparison and repeated pack"
PACK
