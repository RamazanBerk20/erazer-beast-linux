import sys, hid
cmd = int(sys.argv[1], 16); r,g,b,br = (int(x) for x in sys.argv[2:6])
dev = next(d for d in hid.enumerate(0x340e, 0x8002) if d['interface_number'] == 1)
h = hid.device(); h.open_path(dev['path'])
p = [0]*64; p[0]=6; p[1]=cmd; p[2]=4; p[7]=r; p[8]=g; p[9]=b; p[10]=br
p[63] = sum(p[1:63]) & 0xFF
print("wrote", h.write(p))
h.set_nonblocking(0)
resp = h.read(64, 500)
print("reply", bytes(resp).hex(' ') if resp else None)
h.close()
