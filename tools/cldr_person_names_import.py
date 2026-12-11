"""Convert CLDR personNames for one locale to SLDF Phase 8 XML.

Build-host only. `CLDR_MAIN` points at CLDR common/main; `CLDR_LOCALE`
defaults to `en`; `SLDF_PERSON_NAMES_OUT` is an output directory.
CLDR `<alias>` forms are intentionally not resolved in this converter;
`en` + a separate root supply inherited rendering for unimplemented aliases.
"""
from pathlib import Path
import os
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
if person_names is not None:
    for node in person_names.findall("personName"):
        pattern = node.find("namePattern")
        if pattern is None or pattern.text is None:
            continue
        if "↑↑↑" in pattern.text:
            continue  # unresolved CLDR inheritance/alias marker; do not leak
        required = ("order", "length", "usage", "formality")
        if any(not node.attrib.get(key) for key in required):
            continue
        if node.attrib["order"] not in ("givenFirst", "surnameFirst"):
            continue
        attrs = {key: escape(node.attrib[key], {'"': '&quot;'}) for key in required}
        value = escape(pattern.text, {'"': '&quot;'})
        out.append(
            '    <person-name '
            + " ".join(f'{key}="{attrs[key]}"' for key in required)
            + f'>\n      <pattern value="{value}"/>\n    </person-name>'
        )
        count += 1
out += ["  </locale>", "</sldf-dataset>"]
out_dir.mkdir(parents=True, exist_ok=True)
destination_name = locale_name.replace("_", "-") + ".xml"
(out_dir / destination_name).write_text("\n".join(out) + "\n", encoding="utf-8")
print(f"wrote {count} PersonNames patterns for {locale_name}")
