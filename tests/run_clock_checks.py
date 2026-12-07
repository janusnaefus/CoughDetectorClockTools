"""Compile actual tool/decoder/workflow; exercise selection and PTY restoration.

All device transport is simulated in workflow tests. No USB/device I/O.
"""
import argparse,hashlib,json,os,subprocess,time
from pathlib import Path

def main():
    p=argparse.ArgumentParser();p.add_argument('--cc',default='cc');p.add_argument('--out',type=Path,required=True);a=p.parse_args()
    root=Path(__file__).resolve().parents[1];out=a.out.resolve();out.mkdir(exist_ok=False)
    suffix='.exe'if os.name=='nt'else '';results=[]
    for name,source in [('detector-clock','source/detector_clock.c'),('native','tests/detector_clock_native.c'),('workflow','tests/detector_clock_workflow.c')]:
        cmd=[a.cc,'-std=c11','-O2','-Wall','-Wextra','-Werror','-Wno-misleading-indentation','-Wno-unused-function','-Wno-format-truncation',
             '-I'+str(root/'source'),'-I'+str(root/'tests'),str(root/source),str(root/'source/sha256.c'),'-o',str(out/(name+suffix))]
        if os.name=='nt':cmd+=['-lsetupapi','-lcfgmgr32','-ladvapi32']
        r=subprocess.run(cmd,capture_output=True,text=True,timeout=60);(out/(name+'-build.txt')).write_text(r.stdout+r.stderr);assert not r.returncode,r.stderr
        results.append(dict(binary=name,sha256=hashlib.sha256((out/(name+suffix)).read_bytes()).hexdigest()))
    cases=[('native',[], '',0),('detector-clock',['--self-test'],'',0)]
    cases += [('workflow',['--set'],c,0 if c in ('settling','open-race')else 1)for c in
              ('settling','open-race','multiple','initial-permission','return-permission','wrong-uid','queue-unconfirmed','readback-failed','bad-counters','old-firmware','close-failed','cleanup-disappear','offset','sequence-exhausted')]
    cases += [('workflow',['--status'],'status',0),('workflow',['--set','--serial','002600054731500120353351'],'select-dust',0)]
    for name,args,case,expected in cases:
        r=subprocess.run([str(out/(name+suffix)),*args],capture_output=True,text=True,timeout=15,env={**os.environ,'CLOCK_CASE':case})
        (out/((case or name)+'.txt')).write_text(r.stdout+r.stderr)
        assert r.returncode==expected,(case,r.returncode,r.stdout,r.stderr)
        assert 'Press any key to continue'not in r.stdout
        results.append(dict(case=case or name,exit=r.returncode,redirected_no_pause=True))
    if os.name=='posix':
        import pty,select,termios
        for key in (b'x',b'\x03'):
            master,slave=pty.openpty();original=termios.tcgetattr(slave);child=None;transcript=bytearray()
            def until(token):
                end=time.monotonic()+10
                while token not in transcript:
                    assert time.monotonic()<end,bytes(transcript)
                    if select.select([master],[],[],.1)[0]:transcript.extend(os.read(master,4096))
            try:
                child=subprocess.Popen([str(out/'workflow')],stdin=slave,stdout=slave,stderr=slave,env={**os.environ,'CLOCK_CASE':'select-dust','NO_COLOR':'1'})
                until(b'Select device [1-2]:');os.write(master,b'2\n')
                until(b'Type SET');assert b'Selected: DustMonitor | 002600054731500120353351' in transcript
                os.write(master,b'sEt\n');until(b'Press any key to continue')
                # Wait until raw mode is installed before sending a control key.
                deadline=time.monotonic()+2
                while termios.tcgetattr(slave)[3]&termios.ICANON:
                    assert time.monotonic()<deadline;time.sleep(.005)
                os.write(master,key);assert child.wait(timeout=5)==0
                assert termios.tcgetattr(slave)==original
                while select.select([master],[],[],.05)[0]:transcript.extend(os.read(master,4096))
                assert transcript.count(b'PASS:')==1 and b'TEST: sets=1 'in transcript
                (out/('interactive-'+key.hex()+'.txt')).write_bytes(transcript)
                results.append(dict(interactive_key=key.hex(),selected='DustMonitor',one_SET=True,terminal_restored=True))
            finally:
                if child and child.poll()is None:child.kill();child.wait()
                os.close(slave);os.close(master)
    result=dict(passed=True,platform=os.name,receipts=results)
    (out/'completion.json').write_text(json.dumps(result,indent=2)+'\n');print(json.dumps(dict(passed=True,checks=len(results),output=str(out))))

if __name__=='__main__':main()
