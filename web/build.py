#!/usr/bin/env python3
"""OM-2's page: build.py BASE_WEB FWSC BASEURL OUT  (one WordPress Custom HTML block)"""
import sys, re, base64, hashlib, html
web, fw, url, out = sys.argv[1:5]
strip = lambda s: re.sub(r"^import .*?;\n", "", re.sub(r"^export\s+", "", s, flags=re.M), flags=re.M)
js = "".join(strip(open(f"{web}/{f}", encoding="utf-8").read()) + "\n" for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
js += open("installer.js", encoding="utf-8").read().replace("{{SHA}}", hashlib.sha256(open(fw, "rb").read()).hexdigest())
open(out + ".js", "w").write(js)
I = [("BOOM","Schlagzeug: Kick, Snare, Clap, Toms, Hats","TUNE, DECAY, PUNCH, DRIVE"),("TSS","Hats, Shaker, Ride, Congas, Glocke","TONE, DECAY, SPREAD, CRUSH"),("SUB","Bässe, von tief bis ACID","CUTOFF, WEIGHT, GLIDE, DIRT; ACID: CUTOFF, RESO, ENVMOD, DECAY"),("HAUS","Piano, Orgel und Akkorde","BRIGHT, LENGTH, CHORD, WIDTH"),("SAW","Trance- und Rave-Synths","CUTOFF, DETUNE, SYNC, WIDTH"),("VOX","Stimmen und Chöre","VOWEL, CHOP, PITCH, ROBOT"),("VIRUS","Flächen und Sequenzen im Stil virtuell-analoger Synths","CUTOFF, SPREAD, MORPH, SPACE"),("ORIG","32 FM-Klänge vom E-Piano bis zum Log Drum","BRIGHT, LENGTH, VIBE, CHORUS")]
li = "".join(f'<li><span class="om2-pic" role="img" aria-label="Bild von {n}" style="background-image:url({url}om2-monster-072.webp);background-position:{(i%4)*33.3333:.4f}% {(i//4)*100}%"></span><b>{n}</b>{html.escape(d)}<span class="k">{k}</span></li>' for i,(n,d,k) in enumerate(I))
PG = [("TAPES","Acht Songs, auf 1 bis 4 liegen Demos","HOME gedrückt halten"),("PIANOROLL","Noten setzen und verschieben, auch mit Zufall","SEQ"),("GLOBAL","Tempo, Swing, Stimmung, Helligkeit","GLO"),("MIDI","Kanal, Bend, Modulationsrad, Pedal","ARP, dann SELECT eins weiter")]
PG2 = [("TRACKS","Alle Spuren: Stumm, Solo, Lautstärke","SEQ gedrückt halten"),("EDIT","Kopieren, Verdoppeln, Rückgängig und mehr","im Pianoroll EDIT gedrückt halten"),("FX","Echo, Hall, Filter und Pump","FX"),("KEYS","Grundton, Tonleiter, Glide, Akkorde","SEL"),("ENV","Hüllkurve: wie ein Ton an- und ausklingt","ENV"),("LFO","Langsame Welle, die den Klang bewegt","LFO"),("ARP","Arpeggiator: spielt Akkorde Ton für Ton","ARP"),("PLAY","Effekte, Lautstärkegrenze, Anschlag, Transponieren","ARP, dann SELECT zwei weiter")]
pg = "".join(f'<li><span class="om2-pic om2-seite" role="img" aria-label="Bild der Seite {n}" style="background-image:url({url}om2-seiten-072.webp);background-position:{i*33.3333:.4f}% 0%"></span><b>{n}</b>{html.escape(d)}<span class="k">{k}</span></li>' for i,(n,d,k) in enumerate(PG))
pg += "".join(f'<li><span class="om2-pic om2-seite2" role="img" aria-label="Bild der Seite {n}" style="background-position:{(i%4)*33.3333:.4f}% {(i//4)*100}%"></span><b>{n}</b>{html.escape(d)}<span class="k">{k}</span></li>' for i,(n,d,k) in enumerate(PG2))
p = open("page.html", encoding="utf-8").read().replace("{{PAGES2}}", url+"om2-seiten2-072.webp")
for k, v in {"INST": li, "PAGES": pg, "FW": url+"om2-v0-072-firmware.zip", "SRC": url+"om2-v0-072-quellcode.zip", "VIDEO": url+"om2-v0-072.mp4", "POSTER": url+"om2-start-071.webp"}.items(): p = p.replace("{{%s}}" % k, v)
p = "\n".join(l for l in p.split("\n") if l.strip())
# the script goes in as base64: WordPress rewrites & and < inside scripts. Its readable text is in the source ZIP (web/)
b = base64.b64encode(js.encode()).decode()
p += f'''
<script>
/* OM-2 installer, MPL-2.0, from fm1-base (Charles Vestal, Leo Kuroshita). Readable source: web/ in the source ZIP on this page */
(function(){{var b=atob("{b}");var u=Uint8Array.from(b,function(c){{return c.charCodeAt(0)}});import(URL.createObjectURL(new Blob([u],{{type:"text/javascript"}})));
var o=document.getElementById("om2");function fit(){{o.style.marginLeft="0px";var r=o.getBoundingClientRect();var over=r.right+16-document.documentElement.clientWidth;if(over>0)o.style.marginLeft=-Math.min(over,Math.max(0,r.left-16))+"px"}}fit();addEventListener("resize",fit)}})();
</script>
'''
open(out, "w", encoding="utf-8").write(p)
print(len(p))
