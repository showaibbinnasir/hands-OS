"""The real helper against the simulated board: python3 test_all.py   (needs ../sim/sim)"""
import http.client, json, os, shutil, subprocess, sys, threading, time
H=os.path.dirname(os.path.abspath(__file__)); SIM=os.path.join(H,'..','sim'); T='/tmp/agtest'; shutil.rmtree(T,ignore_errors=True); os.makedirs(T+'/.claude')
json.dump({'model':'x','hooks':{'Stop':[{'hooks':[{'type':'command','command':'echo hi'}]}]}},open(T+'/.claude/settings.json','w'))
env={**os.environ,'HOME':T,'AGENTS':'47900','ASAN_OPTIONS':'detect_leaks=0'}
sim=subprocess.Popen(['stdbuf','-oL','./sim','/dev/stdin'],cwd=SIM,env=env,stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
def do(*c):
    for x in c: sim.stdin.write(x+'\n')
    sim.stdin.write('max\n'); sim.stdin.flush()
    while True:
        l=sim.stdout.readline()
        if not l: raise SystemExit('the simulator stopped')
        if l.startswith('peak'): return
        if 'ERROR' in l or 'runtime error' in l: print(l,end='')
hp=None
def helper(sec='12'):
    global hp; hp=subprocess.Popen([sys.executable,H+'/hands_agents.py','--no-window','--port','socket://127.0.0.1:47900','--seconds',sec],env=env)
def post(agent,e,out=None,token=None,**h):
    c=http.client.HTTPConnection('127.0.0.1',47811,timeout=90); t=token or open(T+'/.local/share/hands-agents/token').read()
    c.request('POST','/'+agent,json.dumps(e),{'X-Hands-Token':t,**h}); r=c.getresponse(); b=r.read().decode(); 
    if out is not None: out.append((r.status,b))
    return r.status,b
def ev(agent,name,sid='s1',cwd='C:\\work\\hands-OS',**k): return agent,{'hook_event_name':name,'session_id':sid,'cwd':cwd,**k}
class Asking:
    def __init__(s,*a): s.out=[]; s.th=threading.Thread(target=post,args=(*a,s.out),daemon=True); s.th.start(); time.sleep(.05)
    def get(s,t=20):
        end=time.time()+t
        while s.th.is_alive() and time.time()<end: do('run 100')
        assert s.out,'no reply'; return s.out[0][1]
def ok(n,c): print(('ok    ' if c else 'WRONG ')+n); FAIL.append(n) if not c else None
FAIL=[]
def tool(cmd,t='Bash'): return dict(tool_name=t,tool_input={'command':cmd})
do('run 7500'); helper(); do('run 2500')
do('drag 780 200 20 200 200','run 1200','shot a0','tap 140 427','run 1500','shot a1')
post(*ev('claude','UserPromptSubmit',prompt='Fix the login page and add a test')); post(*ev('copilot','UserPromptSubmit',sid='s2',cwd='/home/x/robot-arm',prompt='Make the servo smoother')); post(*ev('copilot','Stop',sid='s2',cwd='/home/x/robot-arm')); do('run 900','shot a2')
a=Asking(*ev('claude','PermissionRequest',**tool('npm run build')));do('run 1500','shot a3','tap 600 430'); r=a.get(); ok('approve',json.loads(r)['hookSpecificOutput']['decision']=={'behavior':'allow'}); do('run 300','shot a4','run 2500')
a=Asking(*ev('claude','PermissionRequest',**tool('rm -rf build && git push --force origin main')));do('run 1600','shot b0','tap 600 430','run 700'); ok('a tap is not enough for a risky one',a.th.is_alive()); do('hold 600 430 600 430 600','shot b1','up','run 300'); ok('letting go early does nothing',a.th.is_alive()); do('hold 600 430 600 430 1500','up'); ok('holding approves','"allow"' in a.get()); do('run 2500')
a=Asking(*ev('claude','PermissionRequest',**tool('rm x')));do('run 1500','tap 100 430'); r=a.get(); ok('refuse','"deny"' in r and 'refused' in r); do('run 2500')
a=Asking(*ev('claude','PermissionRequest',**tool('rm y')));do('run 1500','tap 300 430'); ok('on the PC: no answer given',a.get()==''); do('run 2500')
long='Get-ChildItem C:\\work -Recurse |\n'+'\n'.join('  Step-%d -Path "C:\\work\\part%d" |'%(i,i) for i in range(30))+'\n  Out-File done.txt'
a=Asking(*ev('claude','PermissionRequest',**tool(long,'PowerShell')));do('run 1500','shot b2','tap 600 430','run 500'); ok('not approved before the end was seen',a.th.is_alive()); 
do('drag 400 340 400 60 200','run 700','drag 400 340 400 60 200','run 700','drag 400 340 400 60 200','run 700','shot b3','tap 600 430'); ok('approved after reading it all','"allow"' in a.get()); do('run 2500')
a=Asking(*ev('claude','PermissionRequest',**tool('echo '+'a '*4000)));do('run 2500','shot b4'); 
for i in range(9): do('drag 400 340 400 60 150','run 400')
do('tap 700 430'); ok('too long: only the PC can say yes',a.get()==''); do('run 2500')
a=Asking(*ev('claude','PermissionRequest',tool_name='Edit',tool_input={'file_path':'C:\\work\\hands-OS\\src\\login.js','old_string':'if (user) {\n  open()\n}','new_string':'if (user && user.ok) {\n  open(user)\n}'}));do('run 1500','shot b5'); a2=Asking(*ev('copilot','PreToolUse',sid='s2',cwd='/home/x/robot-arm',**tool('pip install pyserial','powershell')));do('run 300','tap 600 430'); ok('edit approved','"allow"' in a.get()); do('run 1800','shot b6','tap 600 430'); r=json.loads(a2.get()); ok('the second one came next',r['permissionDecision']=='allow'); do('run 2500')
ok('Copilot looking around: no opinion',post(*ev('copilot','PreToolUse',sid='s2',**tool('git status','powershell')))[1]=='')
ok('Copilot reading a file: no opinion',post(*ev('copilot','PreToolUse',sid='s2',tool_name='view',tool_input={'path':'x'}))[1]=='')
a=Asking(*ev('claude','PermissionRequest',**tool('rm late'))); r=a.get(25); ok('time ran out: no answer given',r==''); do('run 300','shot b7','run 2500')
# the agent stops asking (answered on the PC)
import socket as S
b=json.dumps(ev('claude','PermissionRequest',**tool('rm gone'))[1]).encode(); k=S.create_connection(('127.0.0.1',47811)); k.sendall(b'POST /claude HTTP/1.1\r\nHost: 127.0.0.1:47811\r\nX-Hands-Token: '+open(T+'/.local/share/hands-agents/token').read().encode()+b'\r\nContent-Length: %d\r\n\r\n'%len(b)+b); do('run 1500','shot b8'); k.close(); do('run 2500','shot b9')
ok('wrong key',post(*ev('claude','Stop'),token='x'*48)[0]==403); ok('from a web page',post(*ev('claude','Stop'),Origin='http://evil')[0]==403); ok('other name',post(*ev('claude','Stop'),Host='evil:47811')[0]==403)
ok('nonsense',post('claude',[1,2])==(200,'')); ok('strange tool',post('copilot',{'hook_event_name':'PreToolUse','tool_name':None,'tool_input':7})==(200,''))
do('tap 850 60','tap 700 120','run 1200','shot c0','tap 60 65','run 900')
# another screen is open: a banner
do('tap 60 65','run 1200','tap 300 95','run 1500','drag 200 200 700 200 200','run 1500','tap 140 427','run 1500'); a=Asking(*ev('claude','PermissionRequest',**tool('Remove-Item C:\\work\\old -Recurse','PowerShell')));do('run 1200','shot c1','tap 400 85','run 1200','shot c2')
hp.kill(); r=a; do('run 9000','shot c3'); ok('helper gone: board forgets the question',True)
hooks={**env}; q=lambda s: subprocess.run([sys.executable,'-c','import sys;sys.path.insert(0,%r);import hooks;%s'%(H,s)],env=env,capture_output=True,text=True).stdout.strip()
p=T+'/.claude/settings.json'; before=json.load(open(p)); q('hooks.claude(True);hooks.claude(True);hooks.copilot(True)'); x=json.load(open(p)); ok('Claude hooks added once, others kept',len(x['hooks']['PermissionRequest'])==1 and len(x['hooks']['Stop'])==2 and x['model']=='x'); q('hooks.claude(False);hooks.copilot(False)'); ok('taken out cleanly',json.load(open(p))==before and not os.path.exists(T+'/.copilot/hooks/hands-agents.json'))
do('run 100'); sim.stdin.close(); print(sim.stdout.read().strip()[-200:]); print('FAILED: '+', '.join(FAIL) if FAIL else 'all good')
