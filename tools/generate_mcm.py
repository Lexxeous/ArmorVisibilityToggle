"""Generate the small ESL-flagged MCM registration quest (no custom Papyrus).

Format: Skyrim SE TES4/QUST/VMAD, as documented in TES5Edit wbDefinitionsTES5.
MCM_ConfigBase comes from the installed MCM Helper; no framework scripts are
copied, modified or recompiled. Run this with Python only to regenerate assets.
The Windows builder packages the already generated assets and needs no Python.
"""
from pathlib import Path
import json
import struct as S

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / 'data'
CONFIG = DATA / 'MCM/Config/ArmorVisibilityToggle'
QUEST_ID = 0x03000800

def u16s(text):
    raw = text.encode('utf-8')
    return S.pack('<H', len(raw)) + raw

def sub(tag, raw):
    return tag.encode('ascii') + S.pack('<H', len(raw)) + raw

def record(tag, raw, form=0, flags=0):
    return S.pack('<4sIIIIHH', tag.encode(), len(raw), flags, form, 0, 44, 0) + raw

def create_plugin():
    header = sub('HEDR', S.pack('<fII', 1.7, 1, 0x801))
    header += sub('CNAM', b'Armor Visibility Toggle\0')
    header += sub('SNAM', b'v0.7.0 MCM registration; native DLL owns rendering.\0')
    for master in ['Skyrim.esm', 'SkyUI_SE.esp', 'MCMHelper.esp']:
        header += sub('MAST', master.encode() + b'\0') + sub('DATA', b'\0' * 8)
    # VMAD v5, object format 2, one existing framework script, one string property.
    vmad = S.pack('<HHH', 5, 2, 1) + u16s('MCM_ConfigBase') + b'\0' + S.pack('<H', 1)
    vmad += u16s('ModName') + b'\x02\x01' + u16s('Armor Visibility Toggle')
    # Quest fragment extra-bind version 2, no fragments, empty filename, no aliases.
    vmad += b'\x02' + S.pack('<H', 0) + u16s('') + S.pack('<H', 0)
    quest = sub('EDID', b'AVT_MCM_Registration\0') + sub('VMAD', vmad)
    quest += sub('FULL', b'Armor Visibility Toggle\0')
    quest += sub('DNAM', S.pack('<HBB4sI', 0x0101, 0, 0, b'\0' * 4, 0))
    quest += sub('NEXT', b'')
    quest += sub('ANAM', S.pack('<I', 0))  # Next alias ID; no aliases required.
    quest_record = record('QUST', quest, QUEST_ID)
    group = S.pack('<4sI4sIHHHH', b'GRUP', len(quest_record) + 24, b'QUST', 0, 0, 0, 0, 0)
    return record('TES4', header, flags=0x200) + group + quest_record

DESCRIPTIONS = [
    ('Armour', 'Armour', 'Worn clothing, helmets, gloves, boots and protective armour pieces, including TAWOBA shoulder pieces. Keeps the real items equipped and their bonuses active.'),
    ('Accessories', 'Accessories', 'Jewellery and decorative worn accessories such as necklaces, rings, earrings, circlets and bracelets. Built-in parts of another mesh cannot be hidden separately.'),
    ('Tools', 'Tools', 'Displayed pickaxes, woodcutting axes, fishing rods, torches and lanterns. A genuinely equipped weapon or held torch stays visible. Empty holders belong to Belt items.'),
    ('StowedWeapons', 'Stowed weapons and shields', 'Inventory weapon, ammunition and shield displays attached by IED. Does not hide the actual equipped weapon model, whether drawn or sheathed, or a genuinely equipped shield.'),
    ('BeltItems', 'Belt items and holders', 'Displayed potions, coin bags, pouches, claws, flasks, waterskins, bandoliers, holsters and empty tool/torch/weapon holders. Unknown IED miscellaneous displays also use this category.')
]

def create_config():
    content = [
        {'type': 'header', 'text': 'Categories hidden by the global toggle'},
        {'type': 'text', 'text': 'Checked = hide while toggle is active',
         'help': 'F10 activates or restores the selected categories for all loaded actors. Settings take effect after closing the pause menu. Equipment and bonuses stay intact.'}
    ]
    for key, label, help_text in DESCRIPTIONS:
        content.append({'id': 'b' + key + ':General', 'type': 'toggle', 'text': label,
                        'help': help_text, 'valueOptions': {'sourceType': 'ModSettingBool'}})
    for index, control in enumerate(content):
        control['position'] = index * 2
    return {'modName': 'ArmorVisibilityToggle', 'displayName': 'Armor Visibility Toggle',
        'cursorFillMode': 'topToBottom',
        'content': [{'type': 'header', 'text': 'Armor Visibility Toggle 0.7.0'},
                    {'type': 'text', 'text': 'Select Categories to choose what F10 hides',
                     'help': 'Category settings apply after closing the pause menu. All real equipment and bonuses remain active.'}],
        'pages': [
            {'pageDisplayName': '$AVT_Page_Categories', 'content': content},
            {'pageDisplayName': '$AVT_Page_Controls', 'content': [
                {'type': 'header', 'text': 'Controls'},
                {'id': 'iToggleKey:General', 'type': 'keymap', 'text': 'Global toggle key',
                 'help': 'Keyboard key only. Default F10. Close the pause menu to apply a new binding. This mod leaves your actual equipped weapons visible.',
                 'valueOptions': {'sourceType': 'ModSettingInt'}},
                {'id': 'iDisplayIntervalMS:General', 'type': 'slider', 'text': 'Display refresh interval (ms)',
                 'help': 'Checks third-party displays and late head geometry only while hidden. Default 500 ms. A higher value reduces checking frequency but delays hiding newly attached display objects.',
                 'valueOptions': {'sourceType': 'ModSettingInt', 'min': 100, 'max': 2000, 'step': 100}},
                {'type': 'header', 'text': 'Compatibility'},
                {'type': 'text', 'text': 'Worn gear + IED display support',
                 'help': 'Supports normal equipped armour and IED OBJECT ARMOR/WEAPON/SHIELD/LIGHT/MISC/AMMO attachment nodes. Other display providers need their own adapters. No skeleton bones or arbitrary weapon nodes are hidden.'},
                {'type': 'text', 'text': 'Miraak / full-face helmet repair',
                 'help': 'Restores the FaceGen head and head partitions hidden by a visually suppressed helmet. Actors carrying dismemberment data are excluded from head repair to preserve gore.'},
                {'type': 'text', 'text': 'Version 0.7.0',
                 'help': 'All actors share the category selection. Settings persist in MCM/Settings/ArmorVisibilityToggle.ini. The global hidden/visible state remains saved per savegame.'}
            ]}
        ]}

if __name__ == '__main__':
    CONFIG.mkdir(parents=True, exist_ok=True)
    (DATA / 'SEQ').mkdir(parents=True, exist_ok=True)
    (DATA / 'ArmorVisibilityToggle.esp').write_bytes(create_plugin())
    (DATA / 'SEQ/ArmorVisibilityToggle.seq').write_bytes(S.pack('<I', QUEST_ID))
    (CONFIG / 'config.json').write_text(json.dumps(create_config(), indent=2) + '\n')
    # Unique tokens avoid case-insensitive BSFixedString interning collisions
    # with generic page names in other mods. MCM Helper's page map is case-sensitive.
    translations = DATA / 'Interface/Translations'
    translations.mkdir(parents=True, exist_ok=True)
    (translations / 'ArmorVisibilityToggle_ENGLISH.txt').write_text(
        '$AVT_Page_Categories\tCategories\n'
        '$AVT_Page_Controls\tControls and compatibility\n', encoding='utf-16')
    (CONFIG / 'settings.ini').write_text('[General]\nbArmour=1\nbAccessories=0\nbTools=1\nbStowedWeapons=1\nbBeltItems=1\niToggleKey=68\niDisplayIntervalMS=500\n')
    print('Generated MCM quest, SEQ, category menu and default settings.')
