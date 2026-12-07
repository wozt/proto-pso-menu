#!/usr/bin/env python3
"""Import Kenney Input Prompts ZIP locally, no archive path extraction."""
import pathlib, zipfile, re, argparse

def import_pack(archive):
    out={}; choices={}
    with zipfile.ZipFile(archive) as z:
        for item in z.infolist():
            p=pathlib.PurePosixPath(item.filename); name=p.name.lower()
            if item.is_dir() or item.file_size>2_000_000: continue
            if not re.fullmatch(r'[a-z0-9_-]+\.(png|svg)',name): continue
            if not name.startswith(('keyboard_','mouse_','xbox_','playstation','switch_','wii','generic_','steam_','controller_')): continue
            # Prefer default/light variants over dark duplicates; deterministic order.
            score=(('dark' in item.filename.lower()),len(item.filename),item.filename)
            if name in choices and choices[name]<=score: continue
            data=z.read(item)
            if name.endswith('.png') and not data.startswith(b'\x89PNG\r\n\x1a\n'): continue
            choices[name]=score;out[name]=data
    if not any(n.startswith('keyboard_') and n.endswith('.png') for n in out): raise ValueError('No keyboard PNGs in ZIP')
    return out

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('archive',type=pathlib.Path);p.add_argument('--root',type=pathlib.Path,default=pathlib.Path(__file__).resolve().parents[1]);a=p.parse_args()
    out=a.root/'assets/controls/kenney';out.mkdir(parents=True,exist_ok=True)
    files=import_pack(a.archive)
    for name,data in files.items():
        dest=out/('svg' if name.endswith('.svg') else '')/name;dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(data)
    print(f'Imported {len(files)} Kenney assets into {out}')
