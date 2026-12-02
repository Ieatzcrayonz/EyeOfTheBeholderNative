import struct,sys
def lcw(src):
    dst=bytearray(); i=0
    while i<len(src):
        c=src[i]; i+=1
        if c & 0x80==0:
            cnt=(c>>4)+3; rel=((c&0xf)<<8)|src[i]; i+=1
            for _ in range(cnt): dst.append(dst[-rel])
        elif c & 0x40==0:
            if c==0x80: break
            cnt=c&0x3f; dst+=src[i:i+cnt]; i+=cnt
        else:
            if c==0xfe:
                cnt,v=struct.unpack('<HB',src[i:i+3]); i+=3; dst+=bytes([v])*cnt
            elif c==0xff:
                cnt,pos=struct.unpack('<HH',src[i:i+4]); i+=4
                for k in range(cnt): dst.append(dst[pos+k])
            else:
                cnt=(c&0x3f)+3; pos=struct.unpack('<H',src[i:i+2])[0]; i+=2
                for k in range(cnt): dst.append(dst[pos+k])
    return bytes(dst)
def cps(path):
    d=open(path,'rb').read()
    size,typ,usize,pal=struct.unpack('<HHIH',d[:10])
    assert typ==4,typ
    out=lcw(d[10+pal:])
    return out,usize
if __name__=='__main__':
    out,u=cps(sys.argv[1]); print(len(out),u); open(sys.argv[2],'wb').write(out)
