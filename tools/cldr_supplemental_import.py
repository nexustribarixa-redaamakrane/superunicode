from pathlib import Path
import os
import xml.etree.ElementTree as ET
from xml.sax.saxutils import escape

src=os.environ.get('CLDR_SUPPLEMENTAL','cldr/common/supplemental')
out_dir=Path(os.environ.get('SLDF_SUPPLEMENTAL_OUT','data/sldf/supplemental'))
p=Path(src)/'likelySubtags.xml'
root=ET.parse(p).getroot()
out=['<?xml version="1.0" encoding="UTF-8"?>','<!-- Generated from Unicode CLDR likelySubtags; Unicode License v3. -->','<sldf-dataset xmlns="urn:superunicode:sldf:supplemental:1.0" schema-version="1.0" data-version="1.0" generator="sldf-xmlc">']
n=0
for node in root.iter('likelySubtag'):
    f=node.attrib.get('from',''); t=node.attrib.get('to','')
    if not f or not t: continue
    f=f.replace('_','-').lower();t=t.replace('_','-')
    out.append(f'  <likely-subtag from="{escape(f, {'"':'&quot;'})}" to="{escape(t, {'"':'&quot;'})}"/>')
    n+=1
out.append('</sldf-dataset>')
out_dir.mkdir(parents=True,exist_ok=True)
(out_dir/'likely_subtags.xml').write_text('\n'.join(out)+'\n',encoding='utf-8')
print(f'wrote {n} likely subtags')
