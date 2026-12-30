O=[]
def a(s):O.append(s)
def wire(pts,c,w=2.4):
    d="M"+" L".join(f"{x} {y}" for x,y in pts)
    a(f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linejoin="round" stroke-linecap="round"/>')
def dot(x,y,c):a(f'<circle cx="{x}" cy="{y}" r="4.2" fill="{c}"/>')
def pin(x,y,used=True):
    f="#e0b84a" if used else "#ced4da"
    a(f'<circle cx="{x}" cy="{y}" r="4.5" fill="{f}" stroke="#7a5c12" stroke-width="1"/>')
def t(x,y,s,size=11,fill="#1b1b1b",anchor="middle",wt=400):
    a(f'<text x="{x}" y="{y}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{wt}">{s}</text>')
def gnd(x,y,up=False):
    s=-1 if up else 1
    a(f'<path d="M{x-9} {y}H{x+9}M{x-5.5} {y+5*s}H{x+5.5}M{x-2} {y+10*s}H{x+2}" stroke="#1b1b1b" stroke-width="2" fill="none"/>')
def gwire(x,y,len_=14,up=False):
    y2=y-len_ if up else y+len_
    wire([(x,y),(x,y2)],"#1b1b1b");gnd(x,y2,up)
def rect(x,y,w,h,fill,stroke,rx=6):a(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{rx}" fill="{fill}" stroke="{stroke}" stroke-width="1.5"/>')
def res(x1,x2,y,label,ly):
    a(f'<rect x="{x1}" y="{y-6}" width="{x2-x1}" height="12" rx="2" fill="#f3e6c8" stroke="#5a4a2a" stroke-width="1.2"/>')
    for k in (0.3,0.5,0.7):
        xx=x1+(x2-x1)*k;a(f'<line x1="{xx}" y1="{y-6}" x2="{xx}" y2="{y+6}" stroke="#8a5a2a" stroke-width="2"/>')
    t((x1+x2)/2,ly,label)

