# relgen.py a.bin b.bin total out.h: a and b are the same code linked at 0x10000000 and 0x20000000.
# Writes the image (rebased to 0) and its relocation table as a C header. GPL-3.0-or-later.
import sys, struct
a=open(sys.argv[1],'rb').read(); b=open(sys.argv[2],'rb').read(); total=int(sys.argv[3])
assert len(a)==len(b) and len(a)%2==0
img=bytearray(a); rel=[]
i=0
while i+2<=len(a):
    if a[i:i+2]!=b[i:i+2]:
        x,=struct.unpack_from('>I',a,i); y,=struct.unpack_from('>I',b,i)
        assert y-x==0x10000000 and a[i+2:i+4]==b[i+2:i+4], hex(i)
        struct.pack_into('>I',img,i,x-0x10000000); rel.append(i); i+=4
    else: i+=2
with open(sys.argv[4],'w') as f:
    f.write('#define RES_IMG_LEN %d\n#define RES_TOTAL %d\n#define RES_NREL %d\n'%(len(img),total,len(rel)))
    f.write('static const unsigned short res_rel[RES_NREL]={%s};\n'%','.join(map(str,rel)))
    f.write('static const unsigned char res_img[RES_IMG_LEN] __attribute__((aligned(4)))={%s};\n'%','.join(map(str,img)))
print('img',len(img),'total',total,'relocs',len(rel))
