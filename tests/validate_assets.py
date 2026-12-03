"""Structural checks for the generated MCM registration plugin and settings."""
from pathlib import Path
import configparser
import importlib.util
import json
import struct as S

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('generate_mcm', ROOT / 'tools/generate_mcm.py')
gen = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen)
b = (ROOT / 'data/ArmorVisibilityToggle.esp').read_bytes()
assert b == gen.create_plugin(), 'packaged plugin differs from reproducible generator'

def record(offset, tag):
    signature, size, flags, form, stamp, version, unknown = S.unpack_from('<4sIIIIHH', b, offset)
    assert signature == tag and version == 44
    return b[offset + 24:offset + 24 + size], flags, form, offset + 24 + size

def subs(data):
    at = 0
    result = {}
    while at < len(data):
        tag = data[at:at + 4]
        size = S.unpack_from('<H', data, at + 4)[0]
        value = data[at + 6:at + 6 + size]
        assert len(value) == size
        result.setdefault(tag, []).append(value)
        at += size + 6
    assert at == len(data)
    return result

header, flags, form, offset = record(0, b'TES4')
assert flags == 0x200 and form == 0
h = subs(header)
assert h[b'MAST'] == [b'Skyrim.esm\0', b'SkyUI_SE.esp\0', b'MCMHelper.esp\0']
assert S.unpack('<fII', h[b'HEDR'][0])[1:] == (1, 0x801)
assert b[offset:offset + 4] == b'GRUP'
size = S.unpack_from('<I', b, offset + 4)[0]
assert offset + size == len(b) and b[offset + 8:offset + 12] == b'QUST'
q, _, form, end = record(offset + 24, b'QUST')
assert end == len(b) and form == 0x03000800
q = subs(q)
assert q[b'EDID'] == [b'AVT_MCM_Registration\0']
assert len(q[b'DNAM'][0]) == 12
assert S.unpack_from('<H', q[b'DNAM'][0])[0] == 0x0101
assert q[b'NEXT'] == [b'']
assert q[b'ANAM'] == [S.pack('<I', 0)]
v = q[b'VMAD'][0]
assert S.unpack_from('<HHH', v) == (5, 2, 1)
at = 6

def string():
    global at
    size = S.unpack_from('<H', v, at)[0]
    at += 2
    value = v[at:at + size].decode()
    at += size
    return value

assert string() == 'MCM_ConfigBase'
assert v[at] == 0
at += 1
assert S.unpack_from('<H', v, at)[0] == 1
at += 2
assert string() == 'ModName'
assert v[at:at + 2] == b'\x02\x01'
at += 2
assert string() == 'Armor Visibility Toggle'
assert v[at:] == b'\x02\x00\x00\x00\x00\x00\x00'
assert (ROOT / 'data/SEQ/ArmorVisibilityToggle.seq').read_bytes() == S.pack('<I', form)

config = json.loads((ROOT / 'data/MCM/Config/ArmorVisibilityToggle/config.json').read_text())
assert config == gen.create_config()
assert config['modName'] == 'ArmorVisibilityToggle'
translations = dict(line.split('\t', 1) for line in
    (ROOT / 'data/Interface/Translations/ArmorVisibilityToggle_ENGLISH.txt')
    .read_text(encoding='utf-16').splitlines())
assert translations['$AVT_Page_Categories'] == 'Categories'
assert translations['$AVT_Page_Controls'] == 'Controls and compatibility'
for page in config['pages']:
    assert page['pageDisplayName'].startswith('$AVT_Page_')
    assert page['pageDisplayName'] in translations
categories = config['pages'][0]['content']
assert len([item for item in categories if item['type'] == 'toggle']) == 5
assert [item['position'] for item in categories] == list(range(0, 14, 2))
settings = configparser.ConfigParser()
settings.read(ROOT / 'data/MCM/Config/ArmorVisibilityToggle/settings.ini')
ids = {item['id'] for page in config['pages'] for item in page['content'] if 'id' in item}
assert len(ids) == 7
for setting in ids:
    key, section = setting.split(':')
    assert key in settings[section]
assert settings['General'].getboolean('bArmour')
assert not settings['General'].getboolean('bAccessories')
print('MCM ESP/VMAD/SEQ structure, reproducibility and all 7 setting bindings verified.')
