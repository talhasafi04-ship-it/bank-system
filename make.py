import pandas as pd, matplotlib; matplotlib.use("Agg")
import matplotlib.pyplot as plt
from reportlab.platypus import *
from reportlab.lib.styles import getSampleStyleSheet
from reportlab.lib import colors
from reportlab.lib.pagesizes import A4
from pptx import Presentation
from pptx.util import Inches, Pt
d=pd.read_csv("results.csv")
g=d.groupby(["pattern","n","approach"])
m=g.median(numeric_only=True).reset_index(); sd=g.std(numeric_only=True).reset_index()
A=["Linear","BinarySearch","HashTable"]
def chart(col,pat,title,ylab,fn):
    plt.figure(figsize=(7,3.6))
    for a in A:
        s=m[(m.approach==a)&(m.pattern==pat)]; plt.plot(s.n,s[col],marker="o",label=a)
    plt.xscale("log");plt.yscale("log");plt.title(title);plt.xlabel("Records (n)");plt.ylabel(ylab);plt.legend();plt.tight_layout();plt.savefig(fn,dpi=150);plt.close()
C=[("lookup.png","lookup_ms","random","10,000 lookups, random IDs","ms"),
   ("insert.png","insert_ms","random","Building the store, random arrival","ms"),
   ("memory.png","memory_bytes","random","Estimated container memory","bytes"),
   ("collision.png","lookup_ms","collision","10,000 lookups, collision-heavy IDs","ms")]
for fn,col,p,t,y in C: chart(col,p,t,y,fn)
matrix=[["Criterion","Weight","Linear","Binary","Hash"],["Execution efficiency","30%",1,4,5],["Memory efficiency","20%",5,5,3],["Scalability","20%",1,3,4],["Requirement suitability","20%",2,3,5],["Implementation complexity (5 = easiest)","10%",5,4,3]]
w=[.3,.2,.2,.2,.1]
score=[sum(w[i]*matrix[i+1][c] for i in range(5)) for c in (2,3,4)]
matrix.append(["Weighted score (out of 1)","100%"]+[f"{x/5:.2f}" for x in score])
S=getSampleStyleSheet();st=[]
H=lambda t:st.append(Paragraph(t,S["Heading2"]))
P=lambda t:st.append(Paragraph(t,S["BodyText"]))
def T(rows):
    st.append(Table(rows,repeatRows=1,style=[("GRID",(0,0),(-1,-1),.5,colors.grey),("BACKGROUND",(0,0),(-1,0),colors.lightgrey),("FONTSIZE",(0,0),(-1,-1),8)]));st.append(Spacer(1,8))
st.append(Paragraph("Banking Transaction Search System",S["Title"]))
P("DSA Assignment 04, Project 09. BSSE F25, IIUI. Submitted to: Shakeel Ahmad")
P("Group members and registration numbers: ______________________<br/>Individual contributions: ______________________")
H("1. Problem and requirements")
P("Retrieve a transaction by unique ID while new records keep arriving. Requirements: insert, exact-ID lookup, correct 'not found' result. Workload: n inserts (100 to 100,000), then 10,000 lookups, about half hits and half misses. Constraint: lookups should stay fast as n grows. IDs are assumed unique.")
H("2. Alternatives")
P("<b>Linear:</b> unsorted dynamic array, append and scan. <b>Binary search:</b> array kept sorted by ID; insertion shifts later elements. <b>Hash table:</b> separate chaining stored in vectors, h(id) = id mod capacity, capacity a power of two, doubled when load factor would exceed 0.75. The simple hash is deliberate so that collision behaviour can be measured.")
H("3. Theoretical analysis")
T([["Operation","Linear","Binary search","Hash table"],["Lookup best","O(1)","O(1) here: O(log n)*","O(1)"],["Lookup average","O(n)","O(log n)","O(1), assuming spread keys"],["Lookup worst","O(n)","O(log n)","O(n)"],["Insert best","O(1)","O(log n), append","O(1)"],["Insert average","O(1) amortised","O(n)","O(1) amortised"],["Insert worst","O(n), resize","O(n)","O(n), rehash"],["Total space","O(n)","O(n)","O(n)"],["Auxiliary per lookup","O(1)","O(1)","O(1)"]])
P("*This lower-bound search does not stop early on a match, so its best-case lookup is also O(log n).")
H("4. Method and correctness")
P("g++ 13.3 with -std=c++17 -O2, one core of an Intel Xeon 2.30 GHz virtual machine, fixed random seeds, identical data and queries for all three. Each test ran 5 times; medians and standard deviations are reported. No console I/O is timed. In every run the hit count was checked against an independent std::unordered_set. Memory is estimated from vector capacities (allocator overhead excluded). The collision case stops at 10,000 records because long chains make it O(n), like a linear scan.")
H("5. Results")
for p in ["random","sorted","reverse","collision"]:
    P(f"<b>{p.capitalize()} workload</b> (median ± std. dev. of 5 runs)")
    r=[["n","Approach","Insert all (ms)","10k lookups (ms)","Comparisons/lookup","Memory (bytes)"]]
    for _,x in m[m.pattern==p].iterrows():
        e=sd[(sd.pattern==p)&(sd.n==x.n)&(sd.approach==x.approach)].iloc[0]
        r.append([int(x.n),x.approach,f"{x.insert_ms:.3f} ± {e.insert_ms:.3f}",f"{x.lookup_ms:.3f} ± {e.lookup_ms:.3f}",f"{x.comparisons_per_lookup:.1f}",f"{int(x.memory_bytes):,}"])
    T(r)
for c in C: st.append(Image(c[0],450,231))
H("6. Weighted decision matrix"); T(matrix)
P("Ratings: hash lookup was fastest on well-spread IDs but uses about 1.75 to 2 times the memory and degrades under collisions. Sorted array gives steady lookups and compact memory, but random or reverse arrival makes inserts expensive. Linear search is simplest, but lookup time grows in proportion to n.")
H("7. Recommendation and limitations")
P("Use the <b>hash table</b>. At 100,000 random records, 10,000 lookups took about 0.15 ms, against 1.13 ms for binary search and 221 ms for linear search. It must use a mixing hash function in real use: with IDs spaced 2<super>20</super> apart, the modulo hash was the slowest approach. If IDs always arrive in increasing order and memory is tight, the sorted array is a strong choice. Limitations: in-memory only, no deletion or persistence, synthetic data, one virtual machine; sub-millisecond timings are noisy.")
H("8. Submission evidence")
P("GitHub repository URL: ______________________<br/>LinkedIn post URL: ______________________<br/>Screenshot of the LinkedIn post (showing the GitHub link):")
SimpleDocTemplate("Report.pdf",pagesize=A4).build(st)
pr=Presentation()
def slide(title,lines=(),img=None):
    s=pr.slides.add_slide(pr.slide_layouts[1]); s.shapes.title.text=title; b=s.placeholders[1]
    b.text="\n".join(lines)
    for q in b.text_frame.paragraphs: q.font.size=Pt(22)
    if img: b._element.getparent().remove(b._element); s.shapes.add_picture(img,Inches(.5),Inches(1.8),width=Inches(9))
slide("Banking Transaction Search System",["DSA Project 09, IIUI BSSE F25","Members: ____________"])
slide("Problem",["Find transactions by unique ID","New records keep arriving","100 to 100,000 records, 10,000 lookups"])
slide("Three approaches",["Unsorted array: linear search, O(n)","Sorted array: binary search, O(log n); insert O(n)","Hash table: average O(1), worst O(n)"])
slide("Lookup time",img="lookup.png")
slide("Insert time",img="insert.png")
slide("Collision-heavy IDs",img="collision.png")
slide("Recommendation",[f"Scores: Linear {score[0]/5:.2f}, Binary {score[1]/5:.2f}, Hash {score[2]/5:.2f}","Choose the hash table","Use a mixing hash function in real use","Cost: more memory than the arrays"])
pr.save("Presentation.pptx")
