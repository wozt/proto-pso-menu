#!/usr/bin/env python3
"""Run PSO benchmarks on the current graphical session, preserving old results.
No upload or commit is performed. GPU timing is not inferred from wall time.
"""
import argparse
import csv
import datetime
import io
import os
from pathlib import Path
import platform
import shlex
import subprocess
import sys

BEGIN = '<!-- PSO_LOCAL_BENCHMARKS_BEGIN -->'
END = '<!-- PSO_LOCAL_BENCHMARKS_END -->'

def get(cmd, root):
    try:
        p = subprocess.run(cmd, cwd=root, text=True, capture_output=True, timeout=15)
        return p.stdout.strip() if p.returncode == 0 else 'unavailable'
    except (OSError, subprocess.TimeoutExpired):
        return 'unavailable'

def esc(s): return str(s).replace('|', r'\|').replace('\n', ' ')

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build-dir',default='build')
    parser.add_argument('--frames',type=int,default=120)
    parser.add_argument('--repetitions',type=int,default=3)
    parser.add_argument('--resolution',choices=['480p','720p','1080p','1440p','all'],default='all')
    parser.add_argument('--vsync',choices=['off','on','both'],default='off')
    parser.add_argument('--scenes',choices=['both','ui-cyber','ui'],default='both')
    parser.add_argument('--ui-scale',type=int,choices=[50,100,150,200],default=100,
                        help='demo UI scale for UI-bearing measurements')
    parser.add_argument('--output',default='BENCHMARKS.md')
    args=parser.parse_args()
    if not 1<=args.frames<=100000 or not 1<=args.repetitions<=20: parser.error('invalid frames or repetitions')
    root=Path(__file__).resolve().parents[1]
    build=(root/args.build_dir).resolve(); demo=build/'pso-demo'; overlay=build/'pso-gles-overlay-example'; sdl=build/'pso-benchmark'
    if not demo.is_file(): parser.error(f'build the demo first: {demo}')
    resolutions=['480p','720p','1080p','1440p'] if args.resolution=='all' else [args.resolution]
    syncs=['off','on'] if args.vsync=='both' else [args.vsync]
    scenes=['ui-cyber','ui'] if args.scenes=='both' else [args.scenes]
    modes=[('software',[]),('legacy',[]),('gles-copy',[]),('gles-original',['--gl-smoke']),('gles-tunable',['--gl-tuned-smoke']),('gles-fx',['--gl-fx-smoke'])]
    date=datetime.datetime.now().astimezone().isoformat(timespec='seconds')
    cpu=next((x.split(':',1)[1].strip() for x in Path('/proc/cpuinfo').read_text().splitlines() if x.startswith('model name')),platform.processor()) if Path('/proc/cpuinfo').exists() else platform.processor()
    ram=next((x.split(':',1)[1].strip() for x in Path('/proc/meminfo').read_text().splitlines() if x.startswith('MemTotal')), 'unknown') if Path('/proc/meminfo').exists() else 'unknown'
    lines=['## Local PC presented-frame measurements (0969)', '', f'- Date: {date}',f'- Commit: `{get(["git","rev-parse","HEAD"],root)}`',f'- Worktree status: {"dirty" if get(["git","status","--porcelain"],root) else "clean"}',f'- System: {platform.platform()}',f'- CPU: {cpu}',f'- RAM: {ram}',f'- SDL: {get(["pkg-config","--modversion","sdl2"],root)}',f'- UI Scale: {args.ui_scale}% for demo UI scenes; overlay and SDL benchmark are not applicable.',f'- Frames: {args.frames} per repetition; {args.repetitions} repetitions; 30 warm-up frames per process.', '- Each row below is one independent run, not an inferred GPU execution time.', '- GLES presentation includes CPU-surface flush, upload, shader processing and swap. Overlay uses a static host scene; SDL accelerated uses the existing representative UI benchmark.', '- VSync is reported as requested/available, not physical scanout FPS. Hidden SDL surfaces and compositor behavior can affect presentation. GPU-pass timing: not measured.', '', '```text',get(['glxinfo','-B'],root),'```','','| Backend | Scene | CRT | Resolution | UI Scale | VSync | Renderer | Run | Frames | CPU ms | Present ms | Mean ms | Median | P95 | P99 | FPS |','|---|---|---|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|']
    failures=[]; commands=[]; rows=0
    def run(cmd,rep,env=None):
        nonlocal rows
        cmd=list(map(str,cmd));commands.append(shlex.join(cmd))
        print(f'[{rep}/{args.repetitions}] {shlex.join(cmd)}',flush=True)
        try: p=subprocess.run(cmd,cwd=root,env=env,text=True,capture_output=True,timeout=max(120,args.frames*3))
        except (OSError,subprocess.TimeoutExpired) as e:
            failures.append((shlex.join(cmd),str(e)));return
        results=[l.split('\t')[1:] for l in p.stdout.splitlines() if l.startswith('PSO_BENCH\t')]
        if p.returncode or not results or any(len(x)!=14 for x in results):
            failures.append((shlex.join(cmd),f'exit {p.returncode}; '+(p.stderr.strip().splitlines()[-1] if p.stderr.strip() else 'no valid result')));return
        for x in results:
            row=x[:4]+[str(args.ui_scale)+'%']+x[4:6]+[str(rep)]+x[6:]
            lines.append('| '+' | '.join(map(esc,row))+' |');rows+=1
    for rep in range(1,args.repetitions+1):
        for res in resolutions:
            for vs in syncs:
                for name,flags in modes:
                    backend='gles' if name.startswith('gles') else name
                    for scene in scenes:
                        run([demo,'--backend',backend,'--resolution',res,'--ui-scale',args.ui_scale,'--benchmark-frames',args.frames,'--benchmark-vsync',vs,'--benchmark-scene',scene,*flags],rep)
                if rep==1: # Cyber-only is a baseline; no CRT is applied with the UI hidden.
                    run([demo,'--backend','software','--resolution',res,'--ui-scale',args.ui_scale,'--benchmark-frames',args.frames,'--benchmark-vsync',vs,'--benchmark-scene','cyber'],rep)
                if overlay.is_file(): run([overlay,'--resolution',res,'--benchmark-frames',args.frames,'--benchmark-vsync',vs],rep)
                else: failures.append(('gles-overlay','example not built'))
    # The SDL benchmark accepts the same resolution filter.
    if sdl.is_file():
        lines+=['','### SDL accelerated representative UI (separate benchmark)','','| Resolution | VSync requested | SDL driver | Frames × repetitions | CPU ms | Present ms | Mean ms | Median | P95 | P99 | FPS | Draw calls | Cache bytes |','|---|---|---|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|']
        for vs in syncs:
            cmd=list(map(str,[sdl,'--frames',args.frames,'--repetitions',args.repetitions,'--backend','accelerated','--mode','ui','--crt','off','--vsync',vs,'--resolution',args.resolution]));commands.append(shlex.join(cmd));print(shlex.join(cmd),flush=True)
            try:
                p=subprocess.run(cmd,cwd=root,text=True,capture_output=True,timeout=max(120,args.frames*args.repetitions*4))
                entries=list(csv.DictReader(io.StringIO(p.stdout)))
                if p.returncode or not entries or any('resolution' not in e for e in entries): raise RuntimeError(p.stderr.strip() or 'no valid SDL results')
                for e in entries:
                    if args.resolution!='all' and e['resolution']!=args.resolution:continue
                    fields=[e['resolution'],e['vsync'],e['renderer'],e['frames']+' × '+e['repetitions'],e['cpu_submit_ms'],e['present_ms'],e['frame_mean_ms'],e['frame_median_ms'],e['frame_p95_ms'],e['frame_p99_ms'],e['measured_fps'],e['cyber_draw_calls'],e['cache_bytes']]
                    lines.append('| '+' | '.join(map(esc,fields))+' |');rows+=1
            except (OSError,subprocess.TimeoutExpired,RuntimeError,KeyError,TypeError) as e: failures.append((shlex.join(cmd),str(e)))
    lines+=['','### Unavailable / failed measurements','']
    lines += [f'- `{esc(c)}`: {esc(e)}' for c,e in failures] or ['- None.']
    lines += ['','### Commands','', '```sh', *dict.fromkeys(commands), '```','',f'Completed rows: {rows}. Unavailable/failed runs: {len(failures)}.']
    out=(root/args.output).resolve();old=out.read_text() if out.exists() else '# Benchmark results\n'
    if old.count(BEGIN)!=old.count(END) or old.count(BEGIN)>1:raise RuntimeError('invalid report markers; existing report not modified')
    if BEGIN in old:
        start=old.index(BEGIN);end=old.index(END)+len(END)
        if end<=start:raise RuntimeError('invalid marker order')
        old=old[:start]+old[end:]
    if not rows:
        print('No completed benchmark; existing report preserved.',file=sys.stderr);return 1
    temp=out.with_name(out.name+'.tmp');temp.write_text(old.rstrip()+'\n\n'+BEGIN+'\n'+'\n'.join(lines)+'\n'+END+'\n');os.replace(temp,out)
    print(f'Wrote {out} ({rows} rows, {len(failures)} unavailable/failed).')
    return 0 if not failures else 1
if __name__=='__main__':raise SystemExit(main())
