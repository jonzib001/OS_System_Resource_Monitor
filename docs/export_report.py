"""Render the project's Markdown layout. Requires reportlab and pypdfium2."""
from pathlib import Path
from html import escape
from io import BytesIO
import re
from reportlab.pdfgen import canvas
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import Paragraph, Table, TableStyle
from reportlab.lib.utils import ImageReader
import pypdfium2 as pdfium

root = Path(__file__).resolve().parent
navy = HexColor("#202F58")
ink = HexColor("#151515")
light = HexColor("#F3F4F7")
W,H = A4
L,width = 60,W-120
regular,bold,mono = "Times-Roman","Times-Bold","Courier"

def label(c,x,y,s,size=11,font=regular,color=ink,align="left"):
    c.setFont(font,size)
    c.setFillColor(color)
    {"left":c.drawString, "center":c.drawCentredString, "right":c.drawRightString}[align](x,y,s)


def diagram(name):
    arch = name == "architecture"
    height = {"architecture": 300, "flowchart": 444, "cpu_readings": 183}[name]
    stream = BytesIO()
    c = canvas.Canvas(stream, pagesize=(510, height))
    c.setLineWidth(.9)
    c.setStrokeColor(navy)

    def node(x, y, w, title, detail="", kind="rect"):
        if kind == "decision":
            shape = c.beginPath()
            shape.moveTo(x-w/2, y)
            shape.lineTo(x, y+25)
            shape.lineTo(x+w/2, y)
            shape.lineTo(x, y-25)
            shape.close()
            c.drawPath(shape)
        else:
            c.roundRect(x-w/2, y-17, w, 34, 17 if kind=="end" else 1)
        label(c,x,y+(2 if detail else -3),title,10.6,bold,ink,"center")
        if detail:
            label(c,x,y-10,detail,9.4,regular,ink,"center")

    def arrow(*points):
        for (x,y),(a,b) in zip(points,points[1:]):
            c.line(x,y,a,b)
        dx,dy=(a>x)-(a<x),(b>y)-(b<y)
        for sign in (-1,1):
            c.line(a,b,a-4*dx+sign*2.4*dy,b-4*dy+sign*2.4*dx)

    if arch:
        node(255,270,176,"main","Settings and sample loop","end")
        for x,title,detail,api,kernel,desc in [
            (81,"CPU, RAM and PIDs","read_text / scan_processes","open, read, close, readdir","procfs","openat, read, getdents64"),
            (255,"Time and storage","read_uptime / read_disk","sysinfo, statvfs","Kernel statistics","sysinfo, statfs"),
            (429,"Alert transitions","update_alert / log_event","open, write, close","Event file","openat, write, close")]:
            arrow((255,253),(255,238),(x,238),(x,219))
            node(x,202,154,title,detail)
            arrow((x,185),(x,148))
            node(x,131,154,api)
            arrow((x,114),(x,54))
            node(x,37,154,kernel,desc)
        c.setDash(4,3)
        c.line(1,84,509,84)
        label(c,6,90,"User space",10,bold,navy)
        label(c,6,70,"Kernel space",10,bold,navy)
    elif name == "flowchart":
        node(211,422,207,"main","load_config / install_handlers","end")
        node(211,370,207,"Establish baseline","scan_processes / read_cpu")
        node(211,307,188,"Stop or limit?","","decision")
        node(416,307,159,"Release and exit","free_snapshot","end")
        node(211,243,207,"Wait for next interval","wait_interval / pselect")
        node(211,187,252,"Read counters and match processes","read_cpu / scan_processes / read_memory")
        node(211,131,252,"Calculate rates and evaluate alerts","measure_processes / collect_sample / update_alert")
        node(211,69,188,"Level changed?","","decision")
        node(416,69,159,"Append event","log_event or flag error")
        node(211,19,207,"render_dashboard")
        for start,end in [(405,387),(353,332),(282,260),(226,204),(170,148),(114,94),(44,36)]:
            arrow((211,start),(211,end))
        arrow((305,307),(336.5,307))
        arrow((314.5,243),(416,243),(416,290))
        arrow((305,69),(336.5,69))
        arrow((416,52),(416,19),(314.5,19))
        arrow((107.5,19),(42,19),(42,307),(117,307))
        for x,y,t in [(312,313,"Yes"),(218,269,"No"),(313,75,"Yes"),(221,39,"No"),(347,252,"Stop or error"),(50,273,"Repeat")]:
            label(c,x,y,t,9,bold,navy)
    else:
        for y in (0,10,20,30):
            pos=32+4*y
            c.setStrokeColor(navy if y==10 else HexColor("#B9C1CC"))
            c.setDash(4,3) if y==10 else c.setDash()
            c.line(45,pos,506,pos)
            label(c,38,pos-3,str(y)+"%",10,regular,ink,"right")
        for j,(v,t) in enumerate([(0.50,"Baseline (update 2)"),(23.93,"Warning (update 8)"),(2.52,"Recovery (update 19)")]):
            x=119+j*154
            c.setFillColor(HexColor("#90540D") if j==1 else navy)
            c.rect(x-32,32,64,4*v,fill=1,stroke=0)
            label(c,x,39+4*v,"%.2f%%"%v,12,bold,ink,"center")
            label(c,x,13,t,11,regular,ink,"center")
    c.showPage()
    c.save()
    pdf=pdfium.PdfDocument(stream.getvalue())
    pdf[0].render(scale=3).to_pil().save(root/(name+".png"))


def header(i):
    label(c,L,H-40,"System Resource Monitor",10,regular)
    label(c,W-L,H-40,"CS311 Operating Systems",10,regular,ink,"right")
    c.setLineWidth(.8)
    c.line(L,H-45,W-L,H-45)
    label(c,W/2,32,str(i),11,regular,ink,"center")


def cover(page):
    lines = page.splitlines()
    c.bookmarkPage("cover")
    c.addOutlineEntry("Title page","cover")
    c.drawImage(str(root/"giki-seal.png"),W/2-66,H-180,132,132,mask="auto")
    def center(y,t,size=12,font=regular):
        label(c,W/2,y,t,size,font,ink,"center")
    school=lines[3].split(" of ")
    center(627,school[0]+" of",16,bold)
    center(609,school[1],16,bold)
    center(581,lines[5])
    center(525,"CS311 Operating Systems  |  Semester Project Report",13)
    c.setLineWidth(1.3)
    for y in [495,406]:
        c.line(L,y,W-L,y)
    center(457,lines[0][2:],24,bold)
    center(429,lines[1][3:],16)
    center(357,"Group Members",14,bold)
    for y in (339,317,249):
        c.line(181,y,W-181,y)
    label(c,190,324,"Name",12,bold)
    label(c,300,324,"Registration No.",12,bold)
    for k,row in enumerate([t for t in lines if re.search(r"\d{7}",t)]):
        _,name,number,_=row.split("|")
        label(c,190,300-k*20,name.strip(),12)
        label(c,300,300-k*20,number.strip(),12)
    center(202,"Submitted to "+next(t for t in lines if t.startswith("Instructor")).split(": ")[1],13)
    center(175,lines[7].split("|")[-1].strip())
    url=lines[-1]
    center(114,"GitHub Repository",12,bold)
    label(c,W/2,94,url,11,regular,navy,"center")
    w=c.stringWidth(url,regular,11)
    c.setLineWidth(.45)
    c.line((W-w)/2,92,(W+w)/2,92)
    c.linkURL(url,((W-w)/2,89,(W+w)/2,107))
    c.showPage()


def contents():
    header(1)
    c.bookmarkPage("contents")
    c.addOutlineEntry("Contents","contents")
    label(c,L,H-85,"Contents",19,bold)
    y=H-114
    for i,page in enumerate(pages[1:],2):
        parts=[t for t in page.splitlines() if t.startswith("##")]
        for j,t in enumerate(parts):
            x=L+16 if j else L
            size,font=(10.6,regular) if j else (12,bold)
            title=str(i-1)+("."+str(j) if j else "")+"   "+t.lstrip("# ")
            label(c,x,y,title,size,font)
            label(c,W-L,y,str(i),size,font,ink,"right")
            if j:
                start=x+c.stringWidth(title,font,size)+5
                c.setLineWidth(.45)
                c.setDash(1,4)
                c.line(start,y+1,W-L-20,y+1)
                c.setDash()
            c.linkRect("",str(i),(x,y-2,W-L,y+11),thickness=0)
            y-=12.8
        y-=5
    print("Contents",y)
    c.showPage()


def para(text,size=11.4,color=ink,font=regular):
    text = escape(text)
    text = re.sub(r'https://[^\s]+',lambda m:'<a color="#163E78" href="'+m[0]+'">'+m[0]+'</a>',text)
    return Paragraph(text,ParagraphStyle("body",fontName=font,fontSize=size,
                                         leading=size*1.22,textColor=color))


def render(page,i):
    lines=page.strip().splitlines()
    title=lines.pop(0).lstrip("# ")
    c.bookmarkPage(str(i))
    c.addOutlineEntry(title,str(i))
    header(i)
    label(c,L,H-84,str(i-1)+"   "+title,18,bold)
    y=H-105
    sub=0
    while lines:
        s=lines.pop(0)
        if not s:
            continue
        if s.startswith("### "):
            y-=19
            sub+=1
            label(c,L,y,f"{i-1}.{sub}   "+s[4:],13.5,bold)
            y-=9
        elif s.startswith("|"):
            rows=[s]
            lines.pop(0)
            while lines and lines[0].startswith("|"):
                rows.append(lines.pop(0))
            cells=[[t.strip() for t in row.strip("|").split("|")] for row in rows]
            proportions={2:[.34,.66],3:[.21,.50,.29],4:[.17,.16,.16,.51]}[len(cells[0])]
            if i==8: proportions=[.27,.28,.45]
            if i==11: proportions=[.20,.22,.58]
            if i==12: proportions=[.16,.60,.24]
            table=Table([[para(t,10.6,ink,
                              bold if not j or not k else regular) for k,t in enumerate(row)]
                         for j,row in enumerate(cells)],colWidths=[width*p for p in proportions])
            table.setStyle(TableStyle([("LINEABOVE",(0,0),(-1,0),1,ink),
                ("LINEBELOW",(0,0),(-1,0),.7,ink),
                ("LINEBELOW",(0,-1),(-1,-1),1,ink),
                ("VALIGN",(0,0),(-1,-1),"MIDDLE"),
                ("TOPPADDING",(0,0),(-1,-1),6),("BOTTOMPADDING",(0,0),(-1,-1),6),
                ("LEFTPADDING",(0,0),(-1,-1),9),("RIGHTPADDING",(0,0),(-1,-1),9)]))
            _,h=table.wrap(width,800)
            table.drawOn(c,L,y-h)
            y-=h+13
        elif s.startswith("```"):
            block=[]
            while lines[0]!="```":
                block.append(lines.pop(0))
            lines.pop(0)
            size=min(10.2,(width-22)/(.6*max(map(len,block))))
            h=14*len(block)+17
            c.setFillColor(light)
            c.rect(L,y-h,width,h,stroke=0,fill=1)
            for k,t in enumerate(block):
                label(c,L+10,y-18-14*k,t,size,mono,ink)
            y-=h+12
        elif s.startswith("!["):
            alt,path=s[2:-1].split("](")
            im=ImageReader(str(root/path))
            iw,ih=im.getSize()
            w=width-25 if i in (9,10) else width
            if path.startswith("screenshots/student-"):
                w=328
            h=w*ih/iw
            c.drawImage(im,L+(width-w)/2,y-h,w,h)
            y-=h+6
            p=para(alt,10.3,ink)
            _,h=p.wrap(width,100)
            p.drawOn(c,L,y-h)
            y-=h+12
        else:
            sz=11.3 if i in (5,8,13,14) else 12
            p=para(s,sz)
            _,h=p.wrap(width,800)
            p.drawOn(c,L,y-h)
            y-=h+11
    print(i,round(y))
    c.showPage()


if __name__=="__main__":
    for name in ("architecture","flowchart","cpu_readings"):
        diagram(name)
    pages=(root/"Project_Report.md").read_text(encoding="utf8").split("\n---\n")
    c=canvas.Canvas(str(root/"Project_Report.pdf"),pagesize=A4)
    c.setTitle("System Resource Monitor with Intelligent Resource Alerts")
    c.setAuthor("Jazib Shahid, Faseeh Ansary, Hamza Ali")
    cover(pages[0].strip())
    contents()
    for i,page in enumerate(pages[1:],2):
        render(page,i)
    c.save()
