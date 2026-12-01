#!/usr/bin/env python3
# Eclipse Launcher - generates the eclipse_icons duotone SVG icon pack.
# SPDX-License-Identifier: GPL-3.0-only
import os, sys
OUT = sys.argv[1]
S = "#D1D5DB"   # primary stroke (light gray)
A = "#F59E0B"   # Corona amber accent
V = "#7C3AED"   # Eclipse violet
def ln(d, c=S, w=1.75): return f'<path d="{d}" fill="none" stroke="{c}" stroke-width="{w}" stroke-linecap="round" stroke-linejoin="round"/>'
def fl(d, c=A, o=1): return f'<path d="{d}" fill="{c}" fill-opacity="{o}"/>'
def ci(x, y, r, c=S, fill=False, w=1.75):
    return f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c if fill else "none"}" stroke="{"none" if fill else c}" stroke-width="{w}"/>'
def rc(x, y, w, h, r=2, c=S, fill=False, o=1):
    if fill: return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="{c}" fill-opacity="{o}"/>'
    return f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" fill="none" stroke="{c}" stroke-width="1.75"/>'

I = {
 "launch":      fl("M8 5.5v13a1 1 0 0 0 1.5.86l10.4-6.5a1 1 0 0 0 0-1.72L9.5 4.64A1 1 0 0 0 8 5.5z"),
 "instance-settings": rc(3,3,18,18,4) + ln("M8 9h8M8 15h8") + ci(10,9,1.8,A,True) + ci(14,15,1.8,A,True),
 "settings":    ci(12,12,3,A) + ln("M12 2.8v2.4M12 18.8v2.4M2.8 12h2.4M18.8 12h2.4M5.5 5.5l1.7 1.7M16.8 16.8l1.7 1.7M5.5 18.5l1.7-1.7M16.8 7.2l1.7-1.7") + ci(12,12,6.5),
 "loadermods":  ln("M12 2.8l8 4.6v9.2l-8 4.6-8-4.6V7.4z") + ln("M4 7.4l8 4.6 8-4.6M12 12v9.2") + fl("M12 12l8-4.6v9.2L12 21.2z",A,.35),
 "coremods":    ln("M12 2.8l8 4.6v9.2l-8 4.6-8-4.6V7.4z") + ci(12,12,2.6,A,True),
 "centralmods": rc(3,6,18,14,3) + ln("M3 10h18M8 6V4h8v2") + fl("M9 14h6v2H9z"),
 "worlds":      ci(12,12,9) + ln("M3 12h18M12 3c2.5 2.6 3.8 5.6 3.8 9s-1.3 6.4-3.8 9c-2.5-2.6-3.8-5.6-3.8-9S9.5 5.6 12 3z",A),
 "screenshots": rc(3,5,18,14,3) + ci(9,10,1.8,A,True) + ln("M3 16l5-4 4 3 3-2 6 4"),
 "screenshot-placeholder": rc(3,5,18,14,3) + ci(9,10,1.8,A,True) + ln("M3 16l5-4 4 3 3-2 6 4"),
 "accounts":    ci(12,8,4) + ln("M4.5 20c.9-3.8 4-6 7.5-6s6.6 2.2 7.5 6") + ci(12,8,1.6,A,True),
 "new":         rc(3,3,18,18,5) + ln("M12 8v8M8 12h8",A,2),
 "viewfolder":  ln("M3 7.5A2.5 2.5 0 0 1 5.5 5h4l2 2.2h7A2.5 2.5 0 0 1 21 9.7v7.8a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z") + fl("M3 11h18v6.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z",A,.3),
 "about":       ci(12,12,9) + ln("M12 11v5") + ci(12,7.8,1.1,A,True),
 "help":        ci(12,12,9) + ln("M9.5 9.3a2.6 2.6 0 0 1 5 .9c0 1.7-2.5 2.3-2.5 3.8") + ci(12,17,1.1,A,True),
 "bug":         rc(7,8,10,12,5) + ln("M12 8v12M7 13H3M21 13h-4M8 9 5 6M16 9l3-3M7.5 17.5 4.5 20M16.5 17.5l3 2.5") + ci(12,6,2.5,A,True),
 "cat":         ln("M5 20V9l3-5 2.5 4h3L16 4l3 5v11z") + ci(9.5,13,1.2,A,True) + ci(14.5,13,1.2,A,True),
 "checkupdate": ln("M20 12a8 8 0 1 1-2.3-5.6M20 4v5h-5") + ln("M9 12.5l2 2 4-4",A,2),
 "refresh":     ln("M20 12a8 8 0 1 1-2.3-5.6M20 4v5h-5",S) + ci(12,12,2,A,True),
 "copy":        rc(8,8,13,13,3) + ln("M16 8V5.5A2.5 2.5 0 0 0 13.5 3h-8A2.5 2.5 0 0 0 3 5.5v8A2.5 2.5 0 0 0 5.5 16H8") + fl("M11 13h7v2h-7z"),
 "custom-commands": rc(3,4,18,16,3) + ln("M7 10l3 2-3 2") + ln("M12 15h5",A,2),
 "datapacks":   ln("M4 7l8-4 8 4-8 4z") + ln("M4 12l8 4 8-4M4 17l8 4 8-4") + fl("M4 7l8-4 8 4-8 4z",A,.35),
 "discord":     ln("M7 7.5c3-1.4 7-1.4 10 0l2 9c-1.5 1.3-3 2-4.5 2.4L13.7 17h-3.4l-.8 1.9C8 18.5 6.5 17.8 5 16.5z") + ci(9.5,12.5,1.2,A,True) + ci(14.5,12.5,1.2,A,True),
 "externaltools": ln("M14.5 6.5a4 4 0 0 0-5.3 5.3L3.5 17.5l3 3 5.7-5.7a4 4 0 0 0 5.3-5.3l-2.4 2.4-2.6-.4-.4-2.6z") + ci(5.5,18.5,.9,A,True),
 "java":        ln("M6 10h11v5a4 4 0 0 1-4 4h-3a4 4 0 0 1-4-4z") + ln("M17 11h1.5a2 2 0 0 1 0 4H17M5 21h13") + ln("M10 3c-1 1.3 1 2 0 3.5M13.5 3.5c-1 1.3 1 2 0 3.5",A),
 "language":    ci(12,12,9) + ln("M3 12h18") + ln("M12 3c2.5 2.6 3.8 5.6 3.8 9s-1.3 6.4-3.8 9c-2.5-2.6-3.8-5.6-3.8-9S9.5 5.6 12 3z",A),
 "log":         rc(4,3,16,18,3) + ln("M8 8h8M8 12h8M8 16h5") + ci(17,16,1.2,A,True),
 "minecraft":   rc(4,4,16,16,2) + fl("M7 8h3v3H7zM14 8h3v3h-3z",S) + fl("M10 11h4v2h2v5h-2v-2h-4v2H8v-5h2z",A),
 "news":        rc(3,5,15,15,2.5) + ln("M18 9h2a1 1 0 0 1 1 1v8a2 2 0 0 1-4 0") + fl("M6 8h5v4H6z") + ln("M13 9h2M13 12h2M6 15h9"),
 "notes":       ln("M15 3H6.5A2.5 2.5 0 0 0 4 5.5v13A2.5 2.5 0 0 0 6.5 21h11a2.5 2.5 0 0 0 2.5-2.5V8z") + ln("M15 3v5h5") + ln("M8 13h8M8 17h5",A),
 "proxy":       ci(5,12,2.5) + ci(19,6,2.5) + ci(19,18,2.5) + ln("M7.3 11l9.4-4M7.3 13l9.4 4",A),
 "reddit-alien":ci(12,14,7) + ln("M12 7l1.5-4 4 1") + ci(18.5,4.5,1.5,A,True) + ci(9.3,13.5,1.1,A,True) + ci(14.7,13.5,1.1,A,True),
 "resourcepacks": rc(3,3,18,18,4) + fl("M3 13l5-4 4 3 4-3 5 4v4a4 4 0 0 1-4 4H7a4 4 0 0 1-4-4z",A,.4) + ci(9,8,1.6,A,True),
 "shaderpacks": ci(12,12,8) + ln("M12 4a8 8 0 0 0 0 16z") + fl("M12 4a8 8 0 0 1 0 16z",A,.6),
 "shortcut":    rc(3,3,18,18,4) + ln("M9 15l6-6M10 9h5v5",A,2),
 "star":        fl("M12 3.3l2.6 5.4 5.9.8-4.3 4.1 1 5.8L12 16.6l-5.2 2.8 1-5.8-4.3-4.1 5.9-.8z",A,.9),
 "status-bad":  ci(12,12,9,"#EF4444") + ln("M9 9l6 6M15 9l-6 6","#EF4444",2),
 "status-good": ci(12,12,9,"#22C55E") + ln("M8 12.5l2.6 2.6L16 9.7","#22C55E",2),
 "status-running": ci(12,12,9,A) + fl("M10 8.5v7l5.5-3.5z"),
 "status-yellow": ci(12,12,9,"#FBBF24") + ln("M12 8v5","#FBBF24",2) + ci(12,16,1.1,"#FBBF24",True),
 "status-locked": rc(5,11,14,10,2.5) + ln("M8 11V8a4 4 0 0 1 8 0v3") + ci(12,16,1.4,A,True),
 "status-linked": ln("M10 14a4 4 0 0 0 5.7 0l3-3a4 4 0 0 0-5.7-5.7l-1 1") + ln("M14 10a4 4 0 0 0-5.7 0l-3 3a4 4 0 0 0 5.7 5.7l1-1",A),
 "delete":      ln("M4 7h16M9 7V4.5h6V7M6.5 7l1 12.5a1.5 1.5 0 0 0 1.5 1.5h6a1.5 1.5 0 0 0 1.5-1.5L17.5 7") + ln("M10 11v6M14 11v6","#EF4444"),
 "tag":         ln("M3 12V4.5A1.5 1.5 0 0 1 4.5 3H12l9 9-9 9z") + ci(7.5,7.5,1.5,A,True),
 "export":      ln("M12 15V3M7.5 7.5 12 3l4.5 4.5",A) + ln("M4 13v5.5A2.5 2.5 0 0 0 6.5 21h11a2.5 2.5 0 0 0 2.5-2.5V13"),
 "rename":      ln("M4 20h4L19 9l-4-4L4 16z") + ln("M13 7l4 4",A) + ln("M13 20h7"),
 "server":      rc(3,4,18,7,2) + rc(3,13,18,7,2) + ci(7,7.5,1.1,A,True) + ci(7,16.5,1.1,A,True) + ln("M11 7.5h6M11 16.5h6"),
 "appearance":  ci(12,12,9) + fl("M12 3a9 9 0 0 0 0 18z",A,.85) + ci(12,12,3.2,"#0B0D12",True),
 "launcher":    ci(12,12,8,A) + ci(13.4,11,7.2,"#05060A",True),
 "eclipse-rail-instances": rc(3,3,8,8,2.5) + rc(13,3,8,8,2.5) + rc(3,13,8,8,2.5) + rc(13,13,8,8,2.5,A,True,.85),
 "matrix":      ln("M5 4H3v16h2M19 4h2v16h-2") + ln("M8 15V9l2.5 3L13 9v6M16 9v6",A),
 "instances":   rc(3,3,8,8,2.5) + rc(13,3,8,8,2.5) + rc(3,13,8,8,2.5) + rc(13,13,8,8,2.5,A,True,.85),
 "folder":      ln("M3 7.5A2.5 2.5 0 0 1 5.5 5h4l2 2.2h7A2.5 2.5 0 0 1 21 9.7v7.8a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z") + fl("M3 11h18v6.5a2.5 2.5 0 0 1-2.5 2.5h-13A2.5 2.5 0 0 1 3 17.5z",A,.3),
 "modpacks":    ln("M3 8l9-5 9 5-9 5z") + ln("M3 12.5l9 5 9-5M3 17l9 5 9-5") + fl("M3 8l9-5 9 5-9 5z",A,.4),
 "search":      ci(11,11,6.5) + ln("M16 16l4.5 4.5",A,2),
 "kill":        rc(5,5,14,14,3,"#EF4444",True,.9),
 "edit":        ln("M4 20h4L19 9l-4-4L4 16z") + ln("M13 7l4 4",A),
}
os.makedirs(os.path.join(OUT,"scalable"), exist_ok=True)
for name, body in I.items():
    with open(os.path.join(OUT,"scalable",name+".svg"),"w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" width="24" height="24" viewBox="0 0 24 24">{body}</svg>\n')
with open(os.path.join(OUT,"index.theme"),"w") as f:
    f.write("[Icon Theme]\nName=Eclipse\nComment=Eclipse Launcher duotone icons (corona amber on obsidian)\nInherits=flat_white\nDirectories=scalable\n\n[scalable]\nSize=48\nType=Scalable\nMinSize=16\nMaxSize=256\n")
with open(os.path.join(OUT,"eclipse_icons.qrc"),"w") as f:
    f.write('<!DOCTYPE RCC>\n<RCC version="1.0">\n    <qresource prefix="/icons/eclipse_icons">\n        <file>index.theme</file>\n')
    for n in sorted(I): f.write(f'        <file>scalable/{n}.svg</file>\n')
    f.write('    </qresource>\n</RCC>\n')
print(len(I), "icons")
