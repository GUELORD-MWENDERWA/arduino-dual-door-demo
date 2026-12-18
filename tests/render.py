from pathlib import Path
from subprocess import check_output
import sys
data=check_output([sys.argv[1]],text=True).splitlines()
print('''<svg xmlns="http://www.w3.org/2000/svg" width="1200" height="750" viewBox="0 0 1200 750">
<rect width="1200" height="750" fill="#091925"/>
<g font-family="DejaVu Sans" fill="#f5fdff">
<text x="70" y="84" fill="#63e5bb" font-size="24" letter-spacing="5">ARDUINO UNO   /   SIMULATION</text>''')
print('<text x="66" y="165" font-size="61" font-weight="bold">Dual-door sequence</text>')

events=[(int(line.split()[0]),line) for line in data]
for k,(label,color) in enumerate([("ENTRY","#63e5bb"),("EXIT","#ffb869")]):
    y=273+145*k
    print(f'<text x="70" y="{y+40}" font-size="27">{label}</text>')
    print(f'<rect x="220" y="{y}" width="900" height="65" rx="8" fill="#203647"/>')
    a,b=[ms for ms,line in events if ("Porte entree" if k==0 else "Porte sortie") in line]
    x=220+a*900/13000
    print(f'<rect x="{x}" y="{y}" width="{(b-a)*900/13000}" height="65" rx="8" fill="{color}"/>')
    print(f'<text x="{x+24}" y="{y+42}" font-size="26" fill="#092234">{a/1000:g} – {b/1000:g} s</text>')
for t in range(0,14,2):
    print(f'<text x="{220+t*900/13}" y="562" text-anchor="middle" font-size="24">{t} s</text>')
print('<text x="70" y="671" font-size="25" fill="#b1cbd8">Servo commands  /  One simulated passage</text>')
print('</g></svg>')
