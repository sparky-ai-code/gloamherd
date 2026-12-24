# Sends broken data to a world that is open on this computer; the game must shrug it off. usage: junk.py port seconds
import socket, struct, random, sys, time
port, secs = int(sys.argv[1]), float(sys.argv[2]); random.seed(5); M = 0x484d4c47; end = time.time() + secs; n = 0; ticks = 0
def msg(t, b): return struct.pack('<IB', len(b) + 1, t) + b
def text(s): return bytes([len(s)]) + s
def hello(i): return msg(0, struct.pack('<IHQ', M, 5, i) + text(b'Junk%d' % (i % 90)) + b'\x02')
def command(c, a, b, d): 
    z = lambda x: (lambda v: bytes((v >> s & 127) | (128 if v >> (s + 7) else 0) for s in range(0, 35, 7) if s == 0 or v >> s))((x << 1 ^ x >> 31) & 0xffffffff)
    return msg(4, bytes([c]) + z(a) + z(b) + z(d) + struct.pack('<fff', *(random.choice([0, 5, 1e30, float('nan'), -400]) for _ in range(3))))
while time.time() < end:
    n += 1; k = n % 6
    try:
        s = socket.create_connection(('127.0.0.1', port), 2); s.settimeout(.05)
        if k == 0: s.sendall(random.randbytes(random.randrange(1, 3000)))
        elif k == 1: s.sendall(struct.pack('<I', 0xffffffff) + b'x' * 50)
        elif k == 2: s.sendall(hello(n + 100)[:random.randrange(1, 20)])
        else:
            s.sendall(hello(n + 100))
            for _ in range(60):
                r = random.random()
                if r < .5: s.sendall(command(random.randrange(0, 41), random.choice([-1, 0, 1, 7, 50, 2**31 - 1, -2**31, random.randrange(-5, 400)]), random.randrange(-3, 60), random.randrange(-3, 60)))
                elif r < .9: s.sendall(msg(3, struct.pack('<ffffff', *(random.choice([0, 3, -1e9, 1e38, float('inf'), float('nan'), random.uniform(-900, 900)]) for _ in range(6))) + struct.pack('<fff', random.uniform(-9, 9), random.uniform(-9, 9), random.choice([100, 0, -5, 1e9])) + random.randbytes(3) + bytes([random.randrange(0, 6)]) + struct.pack('<ffffff', *(random.choice([0, 3, 1e30, float('nan'), random.uniform(-900, 900)]) for _ in range(6)))))
                elif k == 5: s.sendall(msg(random.randrange(0, 9), random.randbytes(random.randrange(0, 90))))
                time.sleep(.004)
                try: ticks += len(s.recv(65536))
                except socket.timeout: pass
        s.close()
    except OSError: pass
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); u.sendto(random.randbytes(random.randrange(0, 90)), ('127.0.0.1', port)); u.close()
print('connections', n, 'bytes back', ticks)
