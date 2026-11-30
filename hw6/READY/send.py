import socket, sys

'''
pwntools pattern: "aaaabaaacaaadaaaeaaafaaagaaahaaaiaaajaaakaaalaaamaaanaaaoaaapaaaqaaaraaasaaataaauaaavaaawaaaxaaayaaazaabbaabcaabdaabeaabfaabgaabhaabiaabjaabkaablaabmaabnaaboaabpaabqaabraabsaabtaabuaabvaabwaabxaabyaabzaacbaaccaacdaaceaacfaacgaachaaciaacjaackaaclaacmaacnaacoaacpaacqaacraacsaactaacuaacvaacwaacxaacyaaczaadbaadcaaddaadeaadfaadgaadhaadiaadjaadkaadlaadmaadnaadoaadpaadqaadraadsaadtaaduaadvaadwaadxaadyaad"
'''

pattern = open(sys.argv[1], "rb").read()
request = b"GET " + pattern + b" HTTP/1.1\r\nHost: localhost\r\n\r\n"

s = socket.create_connection(("localhost", 8080))
s.sendall(request)
try:
    print(s.recv(4096))
except OSError:
    pass
s.close()

