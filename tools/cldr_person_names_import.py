"""Convert CLDR personNames for one locale to SLDF Phase 8 XML.

Build-host only. `CLDR_MAIN` points at CLDR common/main; `CLDR_LOCALE`
defaults to `en`; `SLDF_PERSON_NAMES_OUT` is an output directory.
Same-file CLDR `<alias>` personName references are resolved to their target
patterns (chains followed). `↑↑↑` inheritance-marker patterns are skipped
so markers never leak; runtime Core-parent/root fallback covers those keys
only where an exact-key record exists.
"""
from pathlib import Path
import os
import re
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape

source = Path(os.environ.get("CLDR_MAIN", "cldr/common/main"))
locale_name = os.environ.get("CLDR_LOCALE", "en")
out_dir = Path(os.environ.get("SLDF_PERSON_NAMES_OUT", "data/sldf/person-names"))
source_file = source / (locale_name + ".xml")
root = ET.parse(source_file).getroot()
person_names = root.find("personNames")
out = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    f'<!-- Generated from Unicode CLDR {locale_name} personNames; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:person-names:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
    f'  <locale id="{escape(locale_name.replace("_", "-"), {chr(34): "&quot;"})}">',
]
count = 0
REQUIRED = ("order", "length", "usage", "formality")


def node_key(node):
    if any(not node.attrib.get(key) for key in REQUIRED):
        return None
    if node.attrib["order"] not in ("givenFirst", "surnameFirst"):
        return None
    return tuple(node.attrib[key] for key in REQUIRED)


if person_names is not None:
    direct = {}
    aliases = {}
    nodes = []
    for node in person_names.findall("personName"):
        key = node_key(node)
        if key is None:
            continue
        nodes.append((node, key))
        pattern = node.find("namePattern")
        if pattern is not None and pattern.text and "↑↑↑" not in pattern.text:
            direct[key] = pattern.text
            continue
        alias = node.find("alias")
        if alias is not None:
            path = alias.attrib.get("path", "")
            target = []
            ok = True
            for attr in REQUIRED:
                match = re.search(rf"@{attr}='([^']+)'", path)
                if not match:
                    ok = False
                    break
                target.append(match.group(1))
            if ok:
                aliases[key] = tuple(target)

    def resolve(key):
        seen = set()
        current = key
        for _ in range(8):
            if current in direct:
                return direct[current]
            if current in seen or current not in aliases:
                return None
            seen.add(current)
            current = aliases[current]
        return None

    for node, key in nodes:
        text = resolve(key)
        if text is None:
            continue
        attrs = {name: escape(value, {'"': '&quot;'}) for name, value in zip(REQUIRED, key)}
        value = escape(text, {'"': '&quot;'})
        out.append(
            '    <person-name '
            + " ".join(f'{name}="{attrs[name]}"' for name in REQUIRED)
            + f'>\n      <pattern value="{value}"/>\n    </person-name>'
        )
        count += 1
out += ["  </locale>", "</sldf-dataset>"]
out_dir.mkdir(parents=True, exist_ok=True)
destination_name = locale_name.replace("_", "-") + ".xml"
(out_dir / destination_name).write_text("\n".join(out) + "\n", encoding="utf-8")
print(f"wrote {count} PersonNames patterns for {locale_name}")
