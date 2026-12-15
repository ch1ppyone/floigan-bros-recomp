"""Single-session DiscJuggler v2 test image with 320 dummy data sectors."""
from struct import pack
from pathlib import Path
w=lambda *x:pack('<'+'I'*len(x),*x)
mark=bytes.fromhex('000001000000ffffffff')
data=b'X'*2352*320
header=pack('<HH',1,1)+w(0)+mark*2+bytes(4+1+19+4+2)+w(0,320)+bytes(6)+w(1)+bytes(12)+w(0,320)+bytes(16)+w(2)+bytes(29+12)
path = Path('workspace/gfx/tests/fixture.cdi')
path.parent.mkdir(parents=True, exist_ok=True)
path.write_bytes(data+header+w(0x80000004,len(data)))
