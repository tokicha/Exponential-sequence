#!/usr/bin/env python3
"""Run the C++ menu and the Python menu on the same scripted inputs and require identical output
(timings masked), including the files they save. Needs a C++ compiler.   python scripts/menu_parity.py"""
import os, re, shutil, subprocess, sys, tempfile
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
CXX = os.environ.get("CXX", "c++")
BIN = os.path.join(tempfile.mkdtemp(), "cmenu")
subprocess.run([CXX, "-std=c++17", "-O2", "-I" + os.path.join(ROOT, "cpp", "include"),
                os.path.join(ROOT, "cpp", "src", "menu.cpp"), "-o", BIN], check=True)
sys.path.insert(0, os.path.join(ROOT, "python", "src"))
from exponential_sequence import primes as _pr   # only used to build test numbers
PY = [sys.executable, "-m", "exponential_sequence.menu"]
CPP = [BIN]
env_py = dict(os.environ, PYTHONPATH=os.path.join(ROOT, "python", "src"))
def run(cmd,inp,home):
    r=subprocess.run(cmd,input=inp,capture_output=True,text=True,env=dict(env_py,HOME=home),timeout=120)
    out=r.stdout.replace(home,"<HOME>")
    out=re.sub(r"\d+\.\d{3} ms","<T> ms",out); out=re.sub(r"speedup:\s+\d+x","speedup: <S>x",out)
    return out
def P(*items): return "\n".join(items)+"\n"
setp=lambda m,b,a: P("7","4",str(m),str(b),str(a))
cases={
 "table default+csv": P("1","","y","0"),
 "table 30 no csv":   P("1","30","n","0"),
 "table big values":  P("1","60","n","0"),
 "term 22":           P("2","22","0"),
 "term 1 / 37 / 38":  P("2","1","2","37","2","38","0"),
 "term huge (save no)":P("2","100000","n","0"),
 "term huge (save yes)":P("2","50000","y","0"),
 "term bad inputs":   P("2","abc","0","99999999999","","0"),
 "sum 5/0":           P("3","5","3","0","0"),
 "sum big save":      P("3","20000","y","0"),
 "index members":     P("4","441","4","1029","4","9","4","0"),
 "index non-members": P("4","226","4","0","4","abc","4","1","0"),
 "verify default":    P("5","","0"),
 "verify 60":         P("5","60","0"),
 "bench 3000":        P("6","3000","0"),
 "bench 300000":      P("6","300000","0"),
 "params presets":    P("7","2","8","","7","3","8","","7","1","0"),
 "params invalid":    P("7","4","0","abc","","1000000001","5","","1","2","0","3","","0"),
 "menu junk":         P("10","x","","0"),
 "eof at menu":       "",
 "eof in prompt":     "2\n",
 "quit q":            P("q"),
}
geo=[(7,3,3),(3,4,2),(3,8,2),(4,8,2),(5,10,10),(37,3,7),(3,45,5),(1,2,2),(500,2,3),(2,2,2),(6,16,4),(8,2,2)]
for m,b,a in geo:
    cases[f"geometry {m},{b},{a}"]=setp(m,b,a)+P("8","")+P("8","8")+P("0")
cases["geometry bad rows"]=P("8","0","abc","9","3","0")
cases["index on repeated seq"]=setp(7,3,3)+P("4","27","4","81","4","59049","4","0","0")
cases["verify on repeated seq"]=setp(3,4,2)+P("5","500","0")
cases["table 4/2 repeats"]=setp(3,4,2)+P("1","12","n","0")

# ---- option 9: primes
def nextp(n):
    while not _pr.is_probable_prime(n):
        n += 1
    return n
big_prime = nextp(10 ** 99)
big_comp = big_prime + 2 if not _pr.is_probable_prime(big_prime + 2) else big_prime + 4
tests = [0, 1, 2, 3, 4, 47, 49, 53, 97, 100, 561, 1009, 3215031751, 3825123056546413051, 2305843009213693951,
         2 ** 67 - 1, 2 ** 89 - 1, 318665857834031151167461, 3317044064679887385961981, big_prime, big_comp,
         10 ** 299 + 1, 10 ** 300 + 1, 7 * 11 * 13 * 10 ** 40 + 1]
cases["primes: test numbers"] = P(*sum([["9", "1", str(n)] for n in tests], [])) + P("9", "1", "000097", "9", "1", "abc", "9", "1", "", "0")
cases["primes: bad submenu input"] = P("9", "0", "abc", "4", "", "9", "2", "0", "9", "3", "", "9", "2", "5", "0", "9", "2", "5", "10001", "99999999999", "0")
for (m, b, a) in [(37, 3, 7), (7, 3, 3), (3, 45, 5), (3, 2, 5), (3, 4, 2), (1, 2, 2), (500, 2, 3)]:
    cases[f"primes near/next {m},{b},{a}"] = setp(m, b, a) + P(
        "9", "2", "1", "", "9", "2", "2", "10", "9", "2", "3", "50", "9", "2", "5", "10000",
        "9", "3", "1", "9", "3", "2", "9", "3", "3", "9", "3", "22", "9", "3", "37", "0")
cases["primes near big terms"] = setp(3, 45, 5) + P("9", "2", "510", "5", "9", "3", "510", "9", "2", "600", "5", "9", "3", "600", "9", "3", "20000000", "0")
cases["primes huge k estimate"] = setp(3, 45, 5) + P("9", "2", "5000000", "5", "9", "3", "19999999", "0")
cases["primes many found (>40 shown)"] = setp(3, 2, 5) + P("9", "2", "1", "10000", "9", "2", "4", "10000", "0")
bad=0
for name,inp in cases.items():
    h1=tempfile.mkdtemp(); h2=tempfile.mkdtemp()
    a=run(PY,inp,h1); b=run(CPP,inp,h2)
    # compare saved files too
    f1=sorted(os.listdir(os.path.join(h1,"numbers_output"))) if os.path.isdir(os.path.join(h1,"numbers_output")) else []
    f2=sorted(os.listdir(os.path.join(h2,"numbers_output"))) if os.path.isdir(os.path.join(h2,"numbers_output")) else []
    same_files=(f1==f2) and all(open(os.path.join(h1,"numbers_output",f)).read()==open(os.path.join(h2,"numbers_output",f)).read() for f in f1)
    ok=(a==b) and same_files
    if not ok:
        bad+=1; print("MISMATCH:",name, "| files equal:",same_files)
        la,lb=a.split("\n"),b.split("\n")
        for i,(x,y) in enumerate(zip(la,lb)):
            if x!=y: print("   py :",repr(x[:100])); print("   c++:",repr(y[:100])); break
        else: print("   length differs",len(la),len(lb))
    shutil.rmtree(h1); shutil.rmtree(h2)
print(f"\nscenarios: {len(cases)} | identical output (incl. saved files): {len(cases)-bad} | mismatches: {bad}")

sys.exit(1 if bad else 0)
