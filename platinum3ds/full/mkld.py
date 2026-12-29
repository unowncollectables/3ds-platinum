# Insert pspoke's per-overlay data/sinit/bss output sections into devkitARM's 3dsx.ld before .tdata.
import sys
s=open('/opt/devkitpro/devkitARM/arm-none-eabi/lib/3dsx.ld').read()
ov=open(sys.argv[1]).read().split('SECTIONS {',1)[1].rsplit('}',1)[0]
i=s.index('\t.tdata : ALIGN(4)')
# Same guard as SoulSilver's mkld_ss.py (2026-12-29): mi_hwaddr.c sends 0x027ffc00..0x027fffff to DS system RAM, even for the port's own
# memory, so nothing of the program may live there. Platinum ends about 2.2 MiB below it; stop the link if it ever grows into it.
s=s[:i]+ov+'\n'+s[i:]+'''
ASSERT(__end__ <= 0x027ffc00, "The program overlaps DS system RAM (0x027ffc00); move big buffers above 0x02800000 as SoulSilver's mkld_ss.py does")
'''
open(sys.argv[2],'w').write(s)
