# Sits between a guest and a host and damages some of the data for the guest; the guest must never crash. usage: garble.py hostport guestport seconds
import socket, struct, random, sys, threading, time
H, G, secs = int(sys.argv[1]), int(sys.argv[2]), float(sys.argv[3]); random.seed(3); end = time.time() + secs; hits = [0, 0]
def udp():
    u = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); u.bind(('127.0.0.1', G)); u.settimeout(.2); h = socket.socket(socket.AF_INET, socket.SOCK_DGRAM); h.settimeout(1)
    while time.time() < end:
        try: d, a = u.recvfrom(999); h.sendto(d, ('127.0.0.1', H)); r = bytearray(h.recv(999)); r[6:8] = struct.pack('<H', G); u.sendto(r, a)
        except OSError: pass
def pipe(a, b, bad):
    seen = 0
    try:
        while True:
            d = bytearray(a.recv(65536))
            if not d: break
            if bad and seen > 3000 and random.random() < .12:
                for _ in range(random.randrange(1, 12)): d[random.randrange(len(d))] = random.randrange(256)
                hits[1] += 1
            seen += len(d); b.sendall(d)
    except OSError: pass
    for s in (a, b):
        try: s.close()
        except OSError: pass
threading.Thread(target=udp, daemon=True).start(); l = socket.socket(); l.bind(('127.0.0.1', G)); l.listen(5); l.settimeout(.3)
while time.time() < end:
    try: a, _ = l.accept()
    except OSError: continue
    hits[0] += 1; b = socket.create_connection(('127.0.0.1', H)); threading.Thread(target=pipe, args=(a, b, False), daemon=True).start(); threading.Thread(target=pipe, args=(b, a, True), daemon=True).start()
print('joined', hits[0], 'times, damaged', hits[1], 'packets')
