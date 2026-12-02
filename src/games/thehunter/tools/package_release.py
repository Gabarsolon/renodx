"""Package the standalone optimized HDR add-on without development components."""
from pathlib import Path
import hashlib
import json
import zipfile
import pefile

project = Path(__file__).resolve().parents[1]
repo = project.parents[2]
metadata = json.loads((project / 'metadata.json').read_text(encoding='utf-8'))
version = metadata['version']
binary = repo / 'build/Release/renodx-thehunter.addon64'
data = binary.read_bytes()
pe = pefile.PE(data=data)
assert pe.FILE_HEADER.Machine == 0x8664, 'Expected x64'
imports = [item.dll.decode() for item in pe.DIRECTORY_ENTRY_IMPORT]
assert not any('ucrtbased' in name.lower() or name.lower().startswith(('msvcp140d', 'vcruntime140d')) for name in imports), imports
assert not pe.VS_FIXEDFILEINFO[0].FileFlags & 1, 'Debug PE resource flag'
exports = {item.name.decode() for item in pe.DIRECTORY_ENTRY_EXPORT.symbols if item.name}
assert exports == {'NAME', 'DESCRIPTION', 'HunterHDRGetState', 'HunterHDRPrepareTarget'}, exports
for marker in ['renodx-thehunter-core.dll', 'renodx-thehunter-loaded',
               'renodx-thehunter-loader.log', 'HunterHDRGetCore', 'Loaded HDR core generation']:
    assert marker.encode() not in data and marker.encode('utf-16le') not in data, marker
output = repo / 'build/release/thehunter' / version
output.mkdir(parents=True, exist_ok=True)
files = {'renodx-thehunter.addon64': binary}
files.update({name: project / name for name in ['INSTALL.txt', 'CHANGELOG.txt', 'NOTICE.txt']})
files['LICENSE'] = repo / 'LICENSE'
for name, path in {
    'Detours.txt': 'external/Detours/LICENSE.md',
    'MinHook.txt': 'external/minhook/LICENSE.txt',
    'JSON.txt': 'external/json/LICENSE.MIT',
    'Frozen.txt': 'external/frozen/LICENSE',
    'GTL.txt': 'external/gtl/LICENSE',
    'ReShade.txt': 'external/reshade/LICENSE.md',
    'ImGui.txt': 'external/reshade/deps/imgui/LICENSE.txt',
}.items():
    files[f'licenses/{name}'] = repo / path
archive = output / f'theHunterHDR-{version}.zip'
with zipfile.ZipFile(archive, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as package:
    for name, path in files.items():
        package.write(path, name)
with zipfile.ZipFile(archive) as package:
    assert set(package.namelist()) == set(files)
    assert package.read('renodx-thehunter.addon64') == data
(output / binary.name).write_bytes(data)
artifacts = [archive, output / binary.name]
(output / 'SHA256SUMS.txt').write_text(''.join(f'{hashlib.sha256(path.read_bytes()).hexdigest()} *{path.name}\n' for path in artifacts), encoding='ascii')
print(json.dumps({'artifacts': [str(path) for path in artifacts], 'archive_files': list(files), 'imports': imports}, indent=2))
