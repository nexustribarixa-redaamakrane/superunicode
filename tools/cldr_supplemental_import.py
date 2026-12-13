"""Build-host converter: Unicode CLDR likelySubtags + weekData -> SLDF XML.

Environment:
  CLDR_SUPPLEMENTAL      directory containing likelySubtags.xml and
                         supplementalData.xml (default cldr/common/supplemental)
  SLDF_SUPPLEMENTAL_OUT  output directory (default data/sldf/supplemental)

Outputs:
  likely_subtags.xml     unchanged likely-subtag records
  week_data.xml          merged effective weekData records by territory
  week_preference.xml    weekOfPreference ordering by locale
  numbering_systems.xml  numberingSystem id/type/digits/rules metadata
  currency_fractions.xml currencyData fractions by ISO code
  time_data.xml          timeData hour-cycle preferences by key
  calendar_preference.xml calendarPreference ordering by territory
  territory_containment.xml flattened official containment pairs

weekData merging follows CLDR primary entries only: elements carrying an
`alt` attribute (variants) are skipped. Missing aspects inherit the world
territory ("001") record. Weekday names are emitted as CLDR three-letter
codes; the compiler converts them to Sunday=0..Saturday=6.
"""
from pathlib import Path
import os
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape

src = Path(os.environ.get('CLDR_SUPPLEMENTAL', 'cldr/common/supplemental'))
out_dir = Path(os.environ.get('SLDF_SUPPLEMENTAL_OUT', 'data/sldf/supplemental'))
Q = {'"': '&quot;'}

# --- likelySubtags (unchanged format) ---
root = ET.parse(src / 'likelySubtags.xml').getroot()
out = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR likelySubtags; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
n = 0
for node in root.iter('likelySubtag'):
    f = node.attrib.get('from', '')
    t = node.attrib.get('to', '')
    if not f or not t:
        continue
    f = f.replace('_', '-').lower()
    t = t.replace('_', '-')
    out.append(f'  <likely-subtag from="{escape(f, Q)}" to="{escape(t, Q)}"/>')
    n += 1
out.append('</sldf-dataset>')

out_dir.mkdir(parents=True, exist_ok=True)
(out_dir / 'likely_subtags.xml').write_text('\n'.join(out) + '\n', encoding='utf-8')
print(f'wrote {n} likely subtags')

# --- weekData (merged effective records) ---
supp = ET.parse(src / 'supplementalData.xml').getroot()
week_data = supp.find('weekData')
records = {}


def put(territory, field, value):
    records.setdefault(territory, {})[field] = value


if week_data is not None:
    for node in week_data:
        if 'alt' in node.attrib:
            continue
        territories = (node.attrib.get('territories') or '').split()
        if node.tag == 'minDays':
            value = node.attrib.get('count', '')
            for territory in territories:
                put(territory, 'min-days', value)
        elif node.tag == 'firstDay':
            for territory in territories:
                put(territory, 'first-day', node.attrib.get('day', ''))
        elif node.tag == 'weekendStart':
            for territory in territories:
                put(territory, 'weekend-start', node.attrib.get('day', ''))
        elif node.tag == 'weekendEnd':
            for territory in territories:
                put(territory, 'weekend-end', node.attrib.get('day', ''))

def normalize_locale(name):
    parts = name.replace('_', '-').split('-')
    out = []
    for index, part in enumerate(parts):
        if index == 0:
            out.append(part.lower())
        elif len(part) == 4 and part.isalpha():
            out.append(part.capitalize())
        elif (len(part) == 2 and part.isalpha()) or (len(part) == 3 and part.isdigit()):
            out.append(part.upper())
        else:
            out.append(part.lower())
    return '-'.join(out)


week_preferences = {}
if week_data is not None:
    for node in week_data.findall('weekOfPreference'):
        ordering = node.attrib.get('ordering', '')
        for locale_name in (node.attrib.get('locales') or '').split():
            week_preferences.setdefault(normalize_locale(locale_name), ordering)

world = records.get('001', {})
merged = {}
for territory in sorted(records):
    effective = dict(world)
    effective.update(records[territory])
    merged[territory] = effective

wout = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR supplementalData weekData; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for territory in sorted(merged):
    fields = merged[territory]
    attrs = ' '.join(
        f'{key}="{escape(fields[key], Q)}"'
        for key in ('first-day', 'min-days', 'weekend-start', 'weekend-end')
        if key in fields
    )
    wout.append(f'  <week-data territory="{escape(territory, Q)}" {attrs}/>')
wout.append('</sldf-dataset>')
(out_dir / 'week_data.xml').write_text('\n'.join(wout) + '\n', encoding='utf-8')
print(f'wrote {len(merged)} week-data records')

pout = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR supplementalData weekOfPreference; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for locale_name in sorted(week_preferences):
    ordering = week_preferences[locale_name]
    pout.append(
        f'  <week-preference locale="{escape(locale_name, Q)}" ordering="{escape(ordering, Q)}"/>'
    )
pout.append('</sldf-dataset>')
(out_dir / 'week_preference.xml').write_text('\n'.join(pout) + '\n', encoding='utf-8')
print(f'wrote {len(week_preferences)} week-preference records')

# --- numberingSystems metadata ---
ns_root = ET.parse(src / 'numberingSystems.xml').getroot()
ns_systems = []
for node in ns_root.iter('numberingSystem'):
    system_id = node.attrib.get('id', '')
    system_type = node.attrib.get('type', '')
    if not system_id or system_type not in ('numeric', 'algorithmic'):
        continue
    ns_systems.append((system_id, dict(node.attrib)))
ns_systems.sort(key=lambda item: item[0])

nout = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR numberingSystems; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for system_id, attrs in ns_systems:
    extra = ''
    if 'digits' in attrs:
        extra += f' digits="{escape(attrs["digits"], Q)}"'
    if 'rules' in attrs:
        extra += f' rules="{escape(attrs["rules"], Q)}"'
    nout.append(
        f'  <numbering-system id="{escape(system_id, Q)}" type="{escape(attrs["type"], Q)}"{extra}/>'
    )
nout.append('</sldf-dataset>')
(out_dir / 'numbering_systems.xml').write_text('\n'.join(nout) + '\n', encoding='utf-8')
print(f'wrote {len(ns_systems)} numbering-system records')

# --- currency fractions ---
currencies = []
fractions = supp.find('currencyData/fractions') if supp is not None else None
if fractions is not None:
    for node in fractions.findall('info'):
        code = node.attrib.get('iso4217', '')
        if not code or 'digits' not in node.attrib:
            continue
        currencies.append((code, dict(node.attrib)))
currencies.sort(key=lambda item: item[0])

cout = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR supplementalData currency fractions; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for code, attrs in currencies:
    extra = f' digits="{escape(attrs["digits"], Q)}"'
    if 'rounding' in attrs:
        extra += f' rounding="{escape(attrs["rounding"], Q)}"'
    if 'cashDigits' in attrs:
        extra += f' cash-digits="{escape(attrs["cashDigits"], Q)}"'
    if 'cashRounding' in attrs:
        extra += f' cash-rounding="{escape(attrs["cashRounding"], Q)}"'
    cout.append(f'  <currency-fraction code="{escape(code, Q)}"{extra}/>')
cout.append('</sldf-dataset>')
(out_dir / 'currency_fractions.xml').write_text('\n'.join(cout) + '\n', encoding='utf-8')
print(f'wrote {len(currencies)} currency-fraction records')

# --- timeData hour-cycle preferences ---
hour_cycles = {}
time_data = supp.find('timeData') if supp is not None else None
if time_data is not None:
    for node in time_data.findall('hours'):
        preferred = node.attrib.get('preferred', '')
        allowed = node.attrib.get('allowed', '')
        if not preferred or not allowed:
            continue
        for key_token in (node.attrib.get('regions') or '').split():
            key = normalize_locale(key_token) if '_' in key_token else key_token.upper()
            hour_cycles.setdefault(key, (preferred, allowed))

tout = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR supplementalData timeData; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for key in sorted(hour_cycles):
    preferred, allowed = hour_cycles[key]
    tout.append(
        f'  <hour-cycle key="{escape(key, Q)}" preferred="{escape(preferred, Q)}" allowed="{escape(allowed, Q)}"/>'
    )
tout.append('</sldf-dataset>')
(out_dir / 'time_data.xml').write_text('\n'.join(tout) + '\n', encoding='utf-8')
print(f'wrote {len(hour_cycles)} hour-cycle records')

# --- calendar preferences ---
cal_prefs = {}
cal_data = supp.find('calendarPreferenceData') if supp is not None else None
if cal_data is not None:
    for node in cal_data.findall('calendarPreference'):
        ordering = node.attrib.get('ordering', '')
        if not ordering:
            continue
        for territory in (node.attrib.get('territories') or '').split():
            cal_prefs.setdefault(territory.upper(), ordering)

cout2 = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR supplementalData calendarPreference; Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for territory in sorted(cal_prefs):
    cout2.append(
        f'  <calendar-preference territory="{escape(territory, Q)}" ordering="{escape(cal_prefs[territory], Q)}"/>'
    )
cout2.append('</sldf-dataset>')
(out_dir / 'calendar_preference.xml').write_text('\n'.join(cout2) + '\n', encoding='utf-8')
print(f'wrote {len(cal_prefs)} calendar-preference records')

# --- territory containment (official edges, transitive closure) ---
edges = {}
containment = supp.find('territoryContainment') if supp is not None else None
if containment is not None:
    for node in containment.findall('group'):
        if node.attrib.get('status'):
            continue  # grouping/deprecated elements excluded from closure
        source = node.attrib.get('type', '')
        if not source:
            continue
        edges.setdefault(source, set()).update(
            (node.attrib.get('contains') or '').split()
        )

pairs = []
for ancestor in sorted(edges):
    seen = set()
    stack = list(edges[ancestor])
    while stack:
        current = stack.pop()
        if current == ancestor or current in seen:
            continue
        seen.add(current)
        stack.extend(edges.get(current, ()))
    for descendant in sorted(seen):
        pairs.append((ancestor, descendant))
pairs.sort()

tout2 = [
    '<?xml version="1.0" encoding="UTF-8"?>',
    '<!-- Generated from Unicode CLDR supplementalData territoryContainment (official, transitive); Unicode License v3. -->',
    '<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">',
]
for ancestor, descendant in pairs:
    tout2.append(
        f'  <territory-contains ancestor="{escape(ancestor, Q)}" descendant="{escape(descendant, Q)}"/>'
    )
tout2.append('</sldf-dataset>')
(out_dir / 'territory_containment.xml').write_text('\n'.join(tout2) + '\n', encoding='utf-8')
print(f'wrote {len(pairs)} territory-contains records')
