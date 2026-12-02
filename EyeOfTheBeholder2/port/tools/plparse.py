"""Decode a WHDLoad patch list: python plparse.py slave_code.bin offset"""
import sys, struct
c = open(sys.argv[1], 'rb').read(); pl = int(sys.argv[2], 0); p = pl
names = {0:'END',1:'R',2:'P',3:'PS',4:'S',5:'I',6:'B',7:'W',8:'L',9:'A',10:'PA',11:'NOP',12:'C',13:'CB',14:'CW',15:'CL',16:'PSS',17:'NEXT',18:'AB',19:'AW',20:'AL',21:'DATA',22:'ORB',23:'ORW',24:'ORL',25:'GA',26:'BKPT',27:'BELL',28:'IFBW',29:'IFC1',30:'IFC2',31:'IFC3',32:'IFC4',33:'IFC5',34:'IFC1X',35:'IFC2X',36:'IFC3X',37:'IFC4X',38:'IFC5X',39:'ELSE',40:'ENDIF',41:'IFNBW',42:'IFNC1',43:'IFNC2',44:'IFNC3',45:'IFNC4',46:'IFNC5',47:'IFNC1X',48:'IFNC2X',49:'IFNC3X',50:'IFNC4X',51:'IFNC5X',52:'PSA',53:'PSSA',54:'BWD',55:'BWW'}
W = lambda: struct.unpack('>H', c[p:p+2])[0]
while True:
    cmd = W(); p += 2
    op = cmd & 0x3fff; nm = names.get(op, '?%d' % op)
    if op == 0: print('%04x END' % (p - 2)); break
    if op in (40, 39): print('  %s' % nm); continue
    if op >= 28 and op <= 38 or op >= 41 and op <= 51:
        if op in (34,35,36,37,38,47,48,49,50,51): v = W(); p += 2; print('  %s %d' % (nm, v))
        else: print('  %s' % nm)
        continue
    if cmd & 0x8000: a = W(); p += 2
    else: a = struct.unpack('>I', c[p:p+4])[0]; p += 4
    arg = ''
    if op == 9:
        v = struct.unpack('>I', c[p:p+4])[0]; p += 4; print('  %-5s $%06x <- base+$%x' % (nm, a, v)); continue
    if op in (2, 3, 10, 16):
        o = W(); p += 2; arg = '-> slave $%x' % (pl + o if o < 0x8000 else pl + o - 0x10000)
        if op == 16: n = W(); p += 2; arg += ' skip %d' % n
    elif op in (52, 53):
        o1 = W(); p += 2; o2 = struct.unpack('>I', c[p:p+4])[0] if not cmd & 0x8000 else W(); p += 4 if not cmd & 0x8000 else 2
        arg = '-> slave $%x, resume $%x' % (pl + o1, o2)
    elif op in (4, 11, 12): v = W(); p += 2; arg = 'len %d' % v
    elif op in (6, 18, 22): v = W(); p += 2; arg = '$%02x' % (v & 255)
    elif op in (7, 19, 23): v = W(); p += 2; arg = '$%04x' % v
    elif op in (8, 20, 24): v = struct.unpack('>I', c[p:p+4])[0]; p += 4; arg = '$%08x' % v
    elif op == 21:
        n = W(); p += 2; arg = 'data ' + c[p:p+n].hex(); p += n + (n & 1)
    print('  %-5s $%06x %s' % (nm, a, arg))
