# DecaShack - Copyright (C) 2026 LZ1PKS - GNU GPL version 3, see LICENSE
# https_server.py TESTPROGRAM DIR : local HTTPS server with a throw-away certificate
import http.server,ssl,subprocess,sys,threading,time
d=sys.argv[2]; run=lambda *a: subprocess.run(a,check=True,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL)
run('openssl','req','-x509','-newkey','rsa:2048','-nodes','-days','2','-subj','/CN=Test CA','-keyout',d+'/ca.key','-out',d+'/ca.pem'); run('openssl','req','-newkey','rsa:2048','-nodes','-subj','/CN=good.test','-keyout',d+'/sv.key','-out',d+'/sv.csr')
open(d+'/ext','w').write('subjectAltName=DNS:good.test'); run('openssl','x509','-req','-in',d+'/sv.csr','-CA',d+'/ca.pem','-CAkey',d+'/ca.key','-CAcreateserial','-days','2','-extfile',d+'/ext','-out',d+'/sv.pem'); leaked=[]
class H(http.server.BaseHTTPRequestHandler):
    protocol_version='HTTP/1.1'
    def log_message(self,*a): pass
    def go(self):
        b=self.rfile.read(int(self.headers.get('Content-Length',0))).decode(); p=self.path
        if p=='/secret': leaked.append(b)
        if p=='/slow': time.sleep(3); self.close_connection=True; return
        w=lambda t: self.wfile.write(t.encode())
        if p=='/chunked': w('HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n9\r\nResult: 1\r\n17\r\n out of 1 records added\r\n0\r\n\r\n'); return
        if p=='/close': w('HTTP/1.1 200 OK\r\n\r\nno length'); self.close_connection=True; return
        if p=='/cut': w('HTTP/1.1 200 OK\r\nContent-Length: 50\r\n\r\nhalf'); self.close_connection=True; return
        o='x'*300000 if p=='/big' else ' '.join([self.command,p,self.headers['User-Agent'],self.headers.get('Content-Type',''),b]); w('HTTP/1.1 %d X\r\nContent-Length: %d\r\n\r\n'%(503 if p=='/503' else 200,len(o))+o)
    do_GET=do_POST=go
c=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER); c.load_cert_chain(d+'/sv.pem',d+'/sv.key'); s=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); s.daemon_threads=True; s.handle_error=lambda *a:None; s.socket=c.wrap_socket(s.socket,server_side=True,do_handshake_on_connect=False); threading.Thread(target=s.serve_forever,daemon=True).start()
q=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); q.daemon_threads=True; q.handle_error=lambda *a:None; threading.Thread(target=q.serve_forever,daemon=True).start() # the same without encryption
r=subprocess.run([sys.argv[1],str(s.server_address[1]),d+'/ca.pem',str(q.server_address[1])]).returncode
if leaked: print('FAIL: data was sent to an untrusted server'); r=1
print('HTTPS FAIL' if r else 'HTTPS PASS'); sys.exit(r)
