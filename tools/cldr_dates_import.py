from pathlib import Path
import os
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape

CLDR=Path(os.environ.get('CLDR_MAIN', str(Path('cldr') / 'common' / 'main')))
OUT=Path(os.environ.get('SLDF_DATES_OUT', 'data/sldf/dates'))

WEEKDAYS=['sun','mon','tue','wed','thu','fri','sat']

def calendar(loc):
    root=ET.parse(CLDR/f'{loc}.xml').getroot()
    return root.find('.//calendar[@type="gregorian"]')

def names(cal, section, context_tag,width_tag,item_tag,keys,kind='format',width='wide'):
    node=cal.find(f'{section}/{context_tag}[@type="{kind}"]/{width_tag}[@type="{width}"]')
    result={}
    if node is None: return result
    for item in node.findall(item_tag):
        key=item.attrib.get('type')
        if key in keys and item.text and item.text.strip() != '↑↑↑':
            result[key]=item.text
    return result

def months(cal,kind='format',width='wide'):
    vals=names(cal,'months','monthContext','monthWidth','month',[str(i) for i in range(1,13)],kind,width)
    return [vals.get(str(i)) for i in range(1,13)]

def days(cal,kind='format',width='wide'):
    vals=names(cal,'days','dayContext','dayWidth','day',WEEKDAYS,kind,width)
    return [vals.get(k) for k in WEEKDAYS]

def quarters(cal,kind='format',width='wide'):
    vals=names(cal,'quarters','quarterContext','quarterWidth','quarter',['1','2','3','4'],kind,width)
    return [vals.get(str(i)) for i in range(1,5)]

def emit_quarters(vals, abbrevs=None, narrows=None, kind='format'):
    abbrevs=abbrevs or [None]*4; narrows=narrows or [None]*4
    lines=[f'    <quarters context="{kind}">']
    for i,v in enumerate(vals,1):
        if v:
            attrs=[f'number="{i}"',f'wide="{attr(v)}"']
            if abbrevs[i-1]: attrs.append(f'abbreviated="{attr(abbrevs[i-1])}"')
            if narrows[i-1]: attrs.append(f'narrow="{attr(narrows[i-1])}"')
            lines.append('      <quarter '+' '.join(attrs)+'/>')
    lines.append('    </quarters>')
    return '\n'.join(lines)+'\n'

def periods(cal,kind='format',width='abbreviated'):
    node=cal.find(f'dayPeriods/dayPeriodContext[@type="{kind}"]/dayPeriodWidth[@type="{width}"]')
    out={}
    if node is None: return out
    for p in node.findall('dayPeriod'):
        if p.attrib.get('alt'): continue
        key=p.attrib.get('type'); val=p.text
        if key and val: out[key]=val
    return out

def era(cal, form='eraNames', number='0', alt=None):
    node=cal.find(form)
    if node is None:return None
    for e in node.findall('era'):
        if e.attrib.get('type')==number and e.attrib.get('alt')==alt and e.text and e.text.strip()!='↑↑↑':
            return e.text
    for e in node.findall('era'):
        if e.attrib.get('type')==number and not e.attrib.get('alt') and e.text and e.text.strip()!='↑↑↑':
            return e.text
    return None

def pattern(cal,section,kind,length,alt=None):
    length_tag=kind + 'Length'
    node=cal.find(f'{section}/{length_tag}[@type="{length}"]/{kind}')
    if node is None:return None
    # prefer a non-alternate pattern; then any pattern
    for p in node.findall('pattern'):
        if p.attrib.get('alt')==alt if alt else not p.attrib.get('alt'):
            if p.text and p.text.strip()!='↑↑↑':return p.text
    for p in node.findall('pattern'):
        if p.attrib.get('alt')==alt and p.text and p.text.strip()!='↑↑↑':return p.text
    for p in node.findall('pattern'):
        if p.text and p.text.strip()!='↑↑↑':return p.text
    return None

def attr(s):
    return escape(s, {'"':'&quot;'})

def emit_name(parent, tag, value):
    if value: return f'    <{tag} wide="{attr(value)}"/>\n' # not used
    return ''

def emit_months(vals, abbrevs=None, narrows=None, kind='format'):
    abbrevs=abbrevs or [None]*12; narrows=narrows or [None]*12
    lines=[f'    <months context="{kind}">']
    for i,v in enumerate(vals,1):
        if v:
            attrs=[f'number="{i}"',f'wide="{attr(v)}"']
            if abbrevs[i-1]: attrs.append(f'abbreviated="{attr(abbrevs[i-1])}"')
            if narrows[i-1]: attrs.append(f'narrow="{attr(narrows[i-1])}"')
            lines.append('      <month '+' '.join(attrs)+'/>')
    lines.append('    </months>')
    return '\n'.join(lines)+'\n'

def emit_days(vals, abbrevs=None, narrows=None, kind='format'):
    abbrevs=abbrevs or [None]*7; narrows=narrows or [None]*7
    lines=[f'    <weekdays context="{kind}">']
    for i,v in enumerate(vals):
        if v:
            attrs=[f'number="{i}"',f'wide="{attr(v)}"']
            if abbrevs[i]: attrs.append(f'abbreviated="{attr(abbrevs[i])}"')
            if narrows[i]: attrs.append(f'narrow="{attr(narrows[i])}"')
            lines.append('      <weekday '+' '.join(attrs)+'/>')
    lines.append('    </weekdays>')
    return '\n'.join(lines)+'\n'

def emit_locale(sldf_id, loc, full=True, patterns_only=False, extra=''):
    cal=calendar(loc)
    if cal is None:
        return f'  <locale id="{sldf_id}"/>\n'
    chunks=[f'  <locale id="{sldf_id}">\n']
    if not patterns_only:
        forms = ['format','stand-alone'] if sldf_id != 'root' else ['format']
        for kind in forms:
            if any(months(cal,kind=kind)):
                chunks.append(emit_months(months(cal,kind=kind,width='wide'),months(cal,kind=kind,width='abbreviated'),months(cal,kind=kind,width='narrow'),kind=kind))
            if any(days(cal,kind=kind)):
                chunks.append(emit_days(days(cal,kind=kind,width='wide'),days(cal,kind=kind,width='abbreviated'),days(cal,kind=kind,width='narrow'),kind=kind))
            if any(quarters(cal,kind=kind)):
                chunks.append(emit_quarters(quarters(cal,kind=kind,width='wide'),quarters(cal,kind=kind,width='abbreviated'),quarters(cal,kind=kind,width='narrow'),kind=kind))
        p=periods(cal)
        am=p.get('am'); pm=p.get('pm')
        if am=='↑↑↑': am=None
        if pm=='↑↑↑': pm=None
        if am and pm: chunks.append(f'    <am-pm am="{attr(am)}" pm="{attr(pm)}"/>\n')
        bce=era(cal,'eras/eraAbbr','0'); ce=era(cal,'eras/eraAbbr','1')
        bce_wide=era(cal,'eras/eraNames','0'); ce_wide=era(cal,'eras/eraNames','1')
        bce_narrow=era(cal,'eras/eraNarrow','0'); ce_narrow=era(cal,'eras/eraNarrow','1')
        if bce and ce:
            era_attrs=[f'bce="{attr(bce)}"',f'ce="{attr(ce)}"']
            if bce_wide: era_attrs.append(f'bce-wide="{attr(bce_wide)}"')
            if ce_wide: era_attrs.append(f'ce-wide="{attr(ce_wide)}"')
            if bce_narrow: era_attrs.append(f'bce-narrow="{attr(bce_narrow)}"')
            if ce_narrow: era_attrs.append(f'ce-narrow="{attr(ce_narrow)}"')
            chunks.append('    <eras '+' '.join(era_attrs)+'/>\n')
        dp=['midnight','noon']
        morning=p.get('morning1') or p.get('morning'); afternoon=p.get('afternoon1') or p.get('afternoon')
        evening=p.get('evening1') or p.get('evening'); night=p.get('night1') or p.get('night')
        period_attrs=[('midnight','midnight'),('noon','noon'),('morning',morning),('afternoon',afternoon),('evening',evening),('night',night)]
        vals=' '.join(f'{k}="{attr(v)}"' for k,v in period_attrs if p.get(k) or v)
        if vals: chunks.append(f'    <day-periods {vals}/>\n')
    # patterns
    vals=[]
    for prefix,section,kind in [('date','dateFormats','dateFormat'),('time','timeFormats','timeFormat')]:
        for style,length in [('full','full'),('long','long'),('medium','medium'),('short','short')]:
            val=pattern(cal,section,kind,length)
            if val:
                vals.append(f'{prefix}-{style}="{attr(val)}"')
    for style,length in [('full','full'),('long','long'),('medium','medium'),('short','short')]:
        val=pattern(cal,'dateTimeFormats','dateTimeFormat',length)
        if val:
            vals.append(f'datetime-{style}="{attr(val)}"')
    if vals:
        chunks.append('    <patterns\n      '+' '.join(vals)+'/>\n')
    if extra: chunks.append(extra)
    chunks.append('  </locale>\n')
    return ''.join(chunks)

HEADER='''<?xml version="1.0" encoding="UTF-8"?>
<!--
  CLDR-derived SLDF Gregorian data. Source: Unicode CLDR common/main,
  Unicode License v3. See https://github.com/unicode-org/cldr and
  CLDR-UNICODE-LICENSE.txt. Converted subset generated by
  tools/cldr_dates_import.py; no CLDR conformance claim.
-->
<sldf-dataset xmlns="urn:superunicode:sldf:dates:1.0"
              schema-version="1.0" data-version="1.0" generator="sldf-xmlc">
'''
FOOTER='</sldf-dataset>\n'

OUT.mkdir(parents=True,exist_ok=True)

# root receives complete English names + root/Gregorian patterns; en inherits root.
(OUT/'root.xml').write_text(HEADER + emit_locale('root','en',full=True).replace('id="root"','id="root"',1) + FOOTER,encoding='utf-8')
(OUT/'en.xml').write_text(HEADER + emit_locale('en','en',patterns_only=False) + FOOTER,encoding='utf-8')
# Replace en.xml with en + en-US + en-GB, not a conflicting root; en content can inherit root but emit it.
(OUT/'en.xml').write_text(HEADER + emit_locale('en','en') + emit_locale('en-US','en_US',patterns_only=True) + emit_locale('en-GB','en_GB',patterns_only=True) + FOOTER,encoding='utf-8')
(OUT/'de.xml').write_text(HEADER + emit_locale('de','de') + FOOTER,encoding='utf-8')
(OUT/'fr.xml').write_text(HEADER + emit_locale('fr','fr') + FOOTER,encoding='utf-8')
(OUT/'ja.xml').write_text(HEADER + emit_locale('ja','ja') + FOOTER,encoding='utf-8')
(OUT/'zh.xml').write_text(HEADER + emit_locale('zh','zh') + FOOTER,encoding='utf-8')
