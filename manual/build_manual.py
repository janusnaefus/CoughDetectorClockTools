"""Generate PDF and on-card text from one editable CommonMark guide. No device access."""
import argparse,hashlib,json,re,textwrap
from pathlib import Path
from xml.sax.saxutils import escape
from markdown_it import MarkdownIt
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.pdfgen import canvas
from reportlab.platypus import SimpleDocTemplate,Paragraph,Spacer,Preformatted

def parse(source):
    tokens=MarkdownIt('commonmark',{'html':False}).parse(source)
    def blocks(index,closing=None):
        nodes=[]
        while index<len(tokens):
            token=tokens[index]
            if token.type==closing:return nodes,index+1
            if token.type in ('heading_open','paragraph_open'):
                item=tokens[index+1];assert item.type=='inline'
                nodes.append(dict(kind='heading'if token.type=='heading_open'else 'paragraph',
                    level=int(token.tag[1:])if token.type=='heading_open'else 0,inline=item.children or []))
                assert tokens[index+2].nesting==-1;index+=3
            elif token.type in ('bullet_list_open','ordered_list_open'):
                ordered=token.type=='ordered_list_open';items=[];index+=1
                close='ordered_list_close'if ordered else 'bullet_list_close'
                while tokens[index].type!=close:
                    assert tokens[index].type=='list_item_open';item,index=blocks(index+1,'list_item_close');items.append(item)
                nodes.append(dict(kind='list',ordered=ordered,start=int(token.attrGet('start')or 1),items=items));index+=1
            elif token.type in ('fence','code_block'):
                nodes.append(dict(kind='code',text=token.content.rstrip('\n')));index+=1
            else:raise ValueError('Unsupported guide block: '+token.type)
        if closing:raise ValueError('Unclosed guide block: '+closing)
        return nodes,index
    return blocks(0)[0]

def inline(tokens,pdf=False):
    parts=[];links=[]
    for token in tokens:
        kind=token.type
        if kind=='text':parts.append(escape(token.content)if pdf else token.content)
        elif kind in ('softbreak','hardbreak'):parts.append('<br/>'if pdf and kind=='hardbreak'else ' ')
        elif kind=='code_inline':parts.append('<font name="Courier" size="9">'+escape(token.content)+'</font>'if pdf else token.content)
        elif kind in ('strong_open','strong_close','em_open','em_close'):
            if pdf:parts.append({'strong_open':'<b>','strong_close':'</b>','em_open':'<i>','em_close':'</i>'}[kind])
        elif kind=='link_open':
            href=token.attrGet('href');assert href and href.startswith('https://')
            links.append(href)
            if pdf:parts.append('<link href="'+escape(href,{'"':'&quot;'})+'" color="#165b8c">')
        elif kind=='link_close':
            href=links.pop();parts.append('</link>'if pdf else ' ('+href+')')
        else:raise ValueError('Unsupported guide inline: '+kind)
    assert not links;return ''.join(parts)

def plain_text(nodes):
    lines=[]
    def paragraph(text,depth,marker=None):
        prefix='  '*depth+(marker+' 'if marker else '')
        continuation='  '*depth+(' '*len(marker+' ')if marker else '')
        lines.extend(textwrap.wrap(text,width=84,initial_indent=prefix,subsequent_indent=continuation,
                    break_long_words=False,break_on_hyphens=False)or [prefix.rstrip()])
    def emit(blocks,depth=0,marker=None):
        first=True
        for node in blocks:
            kind=node['kind'];bullet=marker if first else None
            if kind=='heading':
                if lines and lines[-1]:lines.append('')
                lines.append(inline(node['inline']));lines.append('')
            elif kind=='paragraph':
                paragraph(inline(node['inline']),depth,bullet)
                if marker is None:lines.append('')
            elif kind=='code':
                lines.extend('  '*depth+'    '+line for line in node['text'].splitlines());lines.append('')
            elif kind=='list':
                for index,item in enumerate(node['items']):
                    emit(item,depth+(1 if marker else 0),str(node['start']+index)+'.'if node['ordered']else '-')
                if marker is None:lines.append('')
            first=False
    emit(nodes)
    return re.sub(r'\n{3,}','\n\n','\n'.join(lines).strip())+'\n'

def pdf_document(nodes,out):
    body=ParagraphStyle('Body',fontName='Helvetica',fontSize=10,leading=14,spaceAfter=6,textColor=colors.HexColor('#1c2931'))
    heading=ParagraphStyle('Heading',parent=body,fontName='Helvetica-Bold',fontSize=14,leading=18,
        spaceBefore=14,spaceAfter=7,textColor=colors.HexColor('#124b67'),keepWithNext=True)
    title_style=ParagraphStyle('Title',parent=heading,fontSize=23,leading=28,spaceBefore=0,spaceAfter=9)
    revision_style=ParagraphStyle('Revision',parent=body,fontSize=9,textColor=colors.HexColor('#52636d'),spaceAfter=12)
    code_style=ParagraphStyle('Code',parent=body,fontName='Courier',fontSize=8.5,leading=11,leftIndent=12)
    story=[];title=inline(nodes[0]['inline']);revision=inline(nodes[1]['inline'])
    def emit(blocks,depth=0,marker=None):
        first=True
        for index,node in enumerate(blocks):
            kind=node['kind'];bullet=marker if first else None
            if kind=='heading':
                p=Paragraph(inline(node['inline'],True),title_style if node['level']==1 else heading)
                p.outline=(inline(node['inline']),0 if node['level']==1 else 1);story.append(p)
            elif kind=='paragraph':
                style=revision_style if inline(node['inline']).startswith('Revision ')else body
                if marker:
                    style=ParagraphStyle('List-'+str(len(story)),parent=body,leftIndent=depth*14+12,
                        bulletIndent=depth*14,bulletFontName='Helvetica',bulletFontSize=9,spaceAfter=4,
                        keepWithNext=index+1<len(blocks)and blocks[index+1]['kind']=='list')
                elif index+1<len(blocks)and blocks[index+1]['kind']=='list':
                    style=ParagraphStyle('List-intro-'+str(len(story)),parent=style,keepWithNext=True)
                story.append(Paragraph(inline(node['inline'],True),style,bulletText=bullet))
            elif kind=='list':
                for item_index,item in enumerate(node['items']):
                    emit(item,depth+(1 if marker else 0),str(node['start']+item_index)+'.'if node['ordered']else '\u2022')
                if not marker:story.append(Spacer(1,3))
            elif kind=='code':story.append(Preformatted(node['text'],code_style))
            first=False
    emit(nodes)
    class GuideDoc(SimpleDocTemplate):
        outline_index=0
        def afterFlowable(self,flowable):
            if hasattr(flowable,'outline'):
                label,level=flowable.outline;key='section-'+str(self.outline_index);self.outline_index+=1
                self.canv.bookmarkPage(key);self.canv.addOutlineEntry(label,key,level=level,closed=False)
    def footer(c,doc):
        c.saveState();c.setStrokeColor(colors.HexColor('#cbd7de'));c.line(44,34,A4[0]-44,34)
        c.setFillColor(colors.HexColor('#52636d'));c.setFont('Helvetica',8)
        c.drawString(44,22,title.replace(' guide','')+' | '+revision+' | Page '+str(doc.page));c.restoreState()
    def stable_canvas(*args,**kwargs):kwargs['invariant']=1;return canvas.Canvas(*args,**kwargs)
    doc=GuideDoc(str(out),pagesize=A4,rightMargin=44,leftMargin=44,topMargin=39,bottomMargin=47,
        title=title,author='CoughDetector and DustMonitor project',subject=revision,creator='manual/build_manual.py')
    doc.build(story,onFirstPage=footer,onLaterPages=footer,canvasmaker=stable_canvas)

def firmware_header(text):
    prefix=('#ifndef CARRIER_PRODUCT_README_H\n#define CARRIER_PRODUCT_README_H\n'
        '/* Generated from canonical CoughDetectorClockTools/manual/CoughDetector-guide.md. */\n'
        '#if defined(CARRIER_PRODUCT_SD005_LOWERCASE_ROOT)\n'
        'static const char product_readme_text[]="CoughDetector temporary SD005 maintenance image. Restore the qualified image.\\n";\n'
        '#elif !defined(CARRIER_PRODUCT_DEVICE_IDENTITY)\n'
        '#include "product_readme_legacy.h"\n'
        '#else\nstatic const char product_readme_text[]=\n')
    return prefix+'\n'.join(json.dumps(line)for line in text.splitlines(keepends=True))+';\n#endif\n#endif\n'

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',type=Path,default=Path(__file__).with_name('CoughDetector-guide.md'))
    p.add_argument('--out',type=Path,default=Path(__file__).with_name('CoughDetector-guide.pdf'))
    p.add_argument('--text-out',type=Path,default=Path(__file__).with_name('CoughDetector-guide.txt'))
    p.add_argument('--firmware-root',type=Path);p.add_argument('--record',type=Path)
    a=p.parse_args();raw=a.source.read_bytes();nodes=parse(raw.decode('utf-8'));text=plain_text(nodes)
    a.text_out.write_bytes(text.encode('utf-8'));pdf_document(nodes,a.out)
    if a.firmware_root:
        root=a.firmware_root.resolve();assert(root/'src/carrier/product_readme.h').is_file()
        (root/'firmware_handoff_package/device_readme.txt').write_bytes(text.encode('utf-8'))
        (root/'src/carrier/product_readme.h').write_bytes(firmware_header(text).encode('ascii'))
    result=dict(source=a.source.name,source_sha256=hashlib.sha256(raw).hexdigest(),
        text_sha256=hashlib.sha256(text.encode()).hexdigest(),text_bytes=len(text.encode()),
        pdf_sha256=hashlib.sha256(a.out.read_bytes()).hexdigest(),pdf_bytes=a.out.stat().st_size,
        hardware_actions=0,canonical='Markdown',firmware_outputs_written=bool(a.firmware_root))
    if a.record:a.record.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result))
if __name__=='__main__':main()
