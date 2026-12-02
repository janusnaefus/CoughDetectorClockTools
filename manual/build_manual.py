"""Build a searchable, linked PDF from the identical on-card text guide.
Requires reportlab5.1.3. No device access or network activity.
"""
import argparse,hashlib,json,re
from pathlib import Path
from xml.sax.saxutils import escape
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import SimpleDocTemplate,Paragraph,Spacer

def linked(text):
    parts=re.split(r'(https://[^\s]+)',text)
    return ''.join('<link href="'+escape(p,{'"':'&quot;'})+'" color="#165b8c">'+escape(p)+'</link>'if p.startswith('https://')else escape(p)for p in parts)

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path,default=Path(__file__).with_name('CoughDetector-guide.txt'))
    p.add_argument('--out',type=Path,default=Path(__file__).with_name('CoughDetector-guide.pdf'));a=p.parse_args()
    raw=a.source.read_bytes();text=raw.decode('ascii');lines=text.splitlines();title,revision=lines[:2]
    body=ParagraphStyle('Body',fontName='Helvetica',fontSize=9.5,leading=13,spaceAfter=5,textColor=colors.HexColor('#1c2931'))
    heading=ParagraphStyle('Heading',parent=body,fontName='Helvetica-Bold',fontSize=12,leading=16,spaceBefore=14,spaceAfter=6,textColor=colors.HexColor('#124b67'),keepWithNext=True)
    headline=ParagraphStyle('Title',parent=heading,fontSize=23,leading=28,spaceBefore=0,spaceAfter=7)
    sub=ParagraphStyle('Revision',parent=body,fontSize=9,textColor=colors.HexColor('#52636d'),spaceAfter=15)
    bullet=ParagraphStyle('Bullet',parent=body,leftIndent=9,firstLineIndent=-9,spaceAfter=3)
    command=ParagraphStyle('Command',parent=body,fontName='Courier',fontSize=8,leading=11,leftIndent=9,spaceAfter=6)
    story=[Paragraph(escape(title),headline),Paragraph(escape(revision),sub)];pending=[];is_bullet=False
    def flush():
        nonlocal pending
        if pending:story.append(Paragraph(linked(' '.join(s.strip()for s in pending)),bullet if is_bullet else body));pending=[]
    for line in lines[2:]:
        stripped=line.strip()
        if not stripped:flush();story.append(Spacer(1,3));continue
        if line.startswith('  dfu-util '):
            flush();is_bullet=False;story.append(Paragraph(escape(stripped),command));continue
        if re.fullmatch(r'[A-Z][A-Z 0-9/():.-]+',stripped) and not line.startswith(' '):
            flush();story.append(Paragraph(escape(stripped),heading));continue
        if stripped.startswith('- '):flush();is_bullet=True;pending=[stripped]
        else:
            if is_bullet and not line.startswith(' '):flush();is_bullet=False
            pending.append(stripped)
    flush()
    def footer(canvas,doc):
        canvas.saveState();canvas.setStrokeColor(colors.HexColor('#cbd7de'));canvas.line(44,34,A4[0]-44,34)
        canvas.setFillColor(colors.HexColor('#52636d'));canvas.setFont('Helvetica',8)
        canvas.drawString(44,22,'CD guide | '+revision+' | Page '+str(doc.page));canvas.restoreState()
    doc=SimpleDocTemplate(str(a.out),pagesize=A4,rightMargin=44,leftMargin=44,topMargin=39,bottomMargin=47,
        title=title,author='CoughDetector project',subject=revision,creator='CoughDetector manual/build_manual.py')
    doc.build(story,onFirstPage=footer,onLaterPages=footer)
    print(json.dumps(dict(source_sha256=hashlib.sha256(raw).hexdigest(),pdf_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),bytes=a.out.stat().st_size)))
if __name__=='__main__':main()
