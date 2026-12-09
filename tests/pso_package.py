import json, os, platform, subprocess, sys, tempfile, zipfile
from pathlib import Path

tool=Path(sys.argv[1]).resolve()
arch=platform.machine()
if arch not in ('x86_64','aarch64','armv7l'): sys.exit(77)
with tempfile.TemporaryDirectory() as tmp:
    p=Path(tmp); src=p/'source'; (src/'bin').mkdir(parents=True); (src/'assets').mkdir()
    # Use a real system ELF, but never execute the package payload.
    (src/'bin/app').write_bytes(Path('/bin/true').read_bytes())
    (src/'assets/icon.bmp').write_bytes(b'test asset')
    (src/'manifest.json').write_text(json.dumps(dict(format=1,sdk_abi=1,id='test-app',name='Test',version='1.0.0',arch=arch,entrypoint='bin/app',icon='assets/icon.bmp')))
    env=dict(os.environ,XDG_DATA_HOME=str(p/'xdg'))
    def run(*args,ok=True):
        r=subprocess.run([sys.executable,str(tool),*map(str,args)],env=env,capture_output=True,text=True)
        assert (r.returncode==0)==ok,(args,r.stdout,r.stderr)
    package=p/'test.psoapp'; run('build',src,package); run('verify',package); run('inspect',package); run('install',package)
    target=p/'xdg/pso/packages/test-app'; assert (target/'bin/app').read_bytes()==(src/'bin/app').read_bytes(); assert os.access(target/'bin/app',os.X_OK)
    run('install',package,ok=False)
    run('launcher-preview',package); run('launcher-install',package)
    record=subprocess.check_output([sys.executable,str(tool),'launcher-install',str(package)],env=env,text=True).strip().split('|')
    assert record[0]=='test-app' and record[3]==str(target/'bin/app') and len(record)==6
    with zipfile.ZipFile(package) as z, zipfile.ZipFile(p/'tampered.psoapp','w') as bad:
        for n in z.namelist(): bad.writestr(n,b'bad' if n=='assets/icon.bmp' else z.read(n))
    run('verify',p/'tampered.psoapp',ok=False)
    with zipfile.ZipFile(package) as z, zipfile.ZipFile(p/'traversal.psoapp','w') as bad:
        for n in z.namelist(): bad.writestr(n,z.read(n))
        bad.writestr('../escape',b'bad')
    run('install',p/'traversal.psoapp',ok=False); assert not (p/'escape').exists()
    run('verify-installed','test-app')
    manifest=src/'manifest.json'; m=json.loads(manifest.read_text()); m['version']='1.1.0'; manifest.write_text(json.dumps(m))
    new=p/'update.psoapp'; run('build',src,new)
    run('launcher-update',new,'test-app'); assert json.loads((target/'manifest.json').read_text())['version']=='1.1.0'
    run('launcher-rollback','test-app'); assert json.loads((target/'manifest.json').read_text())['version']=='1.0.0'
    run('update',new,'test-app'); assert json.loads((target/'manifest.json').read_text())['version']=='1.1.0'
    run('launcher-remove','test-app'); assert not target.exists()
    run('launcher-rollback','test-app'); assert target.exists()
    run('update',package,'test-app',ok=False)
    run('update',package,'test-app','--allow-downgrade')
    assert json.loads((target/'manifest.json').read_text())['version']=='1.0.0'
    run('update',new,'test-app')
    run('uninstall','test-app'); assert not target.exists()
    def job(*args,cancel=False,ok=True):
        with subprocess.Popen([sys.executable,str(tool),'--job',*map(str,args)],env=env,stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True) as proc:
            if cancel: proc.stdin.close()
            lines=proc.stdout.read().splitlines(); code=proc.wait(timeout=20)
            assert (code==0)==ok,(args,code,lines)
            if cancel: assert '@cancelled' in lines
            return lines
    lines=job('launcher-preview',new)
    assert any(line.startswith('@progress 1 ') for line in lines)
    version,token=lines[-1].split('|')[-1].split()
    assert version=='1.1.0' and len(token)==64
    job('launcher-install-stage',new,'--expected-manifest','0'*64,ok=False)
    assert not target.exists()
    job('launcher-install-stage',new,'--expected-manifest',token,cancel=True,ok=False)
    assert not target.exists()
    lines=job('launcher-install-stage',new,'--expected-manifest',token)
    assert '@commit' in lines and any(line.startswith('@progress 2 ') for line in lines)
    marker=target.parent/'.newtxn-test-app'; assert target.exists() and marker.is_file()
    job('launcher-install-abort','test-app'); assert not target.exists() and not marker.exists()
    job('launcher-install-stage',new,'--expected-manifest',token)
    job('launcher-install-finish','test-app'); assert target.exists() and not marker.exists()
    # Importing an existing package must never make it eligible for deletion on abort.
    job('launcher-install-stage',new,'--expected-manifest',token)
    job('launcher-install-abort','test-app'); assert target.exists()
    job('launcher-remove','test-app',cancel=True,ok=False); assert target.exists()
    job('launcher-remove','test-app'); assert not target.exists()
    job('launcher-rollback','test-app'); assert target.exists()
    job('launcher-remove','test-app'); job('launcher-finalize','test-app'); assert not target.exists()
    (src/'assets/link').symlink_to('/bin/true'); run('build',src,p/'bad.psoapp',ok=False)
print('PSO package tests passed')
