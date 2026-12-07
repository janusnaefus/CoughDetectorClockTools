"""Generate both manuals from the shared Cough master and Dust-only sections."""
import hashlib,json,re
from pathlib import Path
from build_manual import parse,plain_text,pdf_document

def sections(text):
    parts=re.split(r'(?m)^## (.+)\n',text)
    return parts[0],dict(zip(parts[1::2],parts[2::2]))

def main():
    root=Path(__file__).resolve().parent
    master=(root/'CoughDetector-guide.md').read_text(encoding='utf-8')
    overrides=(root/'DustMonitor-sections.md').read_text(encoding='utf-8')
    intro,common=sections(master);dust_intro,specific=sections(overrides)
    assert set(specific)<=set(common)
    lead=intro.split('\n\n',2)[2]
    dust=dust_intro.strip()+'\n\n'+lead
    for name,body in common.items():
        selected=specific.get(name,body).replace('{{shared}}',body.strip())
        heading='Importing sensor CSV'if name=='Exporting magnetic CSV'else name
        dust+='## '+heading+'\n\n'+selected.strip()+'\n\n'
    (root/'DustMonitor-guide.md').write_bytes(dust.rstrip().encode('utf-8')+b'\n')
    records=[]
    for stem,source in [('CoughDetector',master),('DustMonitor',dust.rstrip()+'\n')]:
        nodes=parse(source);text=plain_text(nodes)
        (root/(stem+'-guide.txt')).write_bytes(text.encode('utf-8'))
        pdf=root/(stem+'-guide.pdf');pdf_document(nodes,pdf)
        records.append(dict(device=stem,markdown_sha256=hashlib.sha256(source.encode()).hexdigest(),
                            text_bytes=len(text.encode()),text_sha256=hashlib.sha256(text.encode()).hexdigest(),
                            pdf_bytes=pdf.stat().st_size,pdf_sha256=hashlib.sha256(pdf.read_bytes()).hexdigest()))
    (root/'build-record.json').write_text(json.dumps(dict(canonical='Cough master plus Dust section overrides',manuals=records),indent=2)+'\n')
    print(json.dumps(records))

if __name__=='__main__':main()
