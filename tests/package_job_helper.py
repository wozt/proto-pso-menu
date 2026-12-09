# Synthetic helper for the C bridge test; never installs or executes anything.
import sys, select, time
assert sys.argv[1]=='--job' and sys.argv[3]=='fixture'
print('@progress 1 0 100',flush=True)
if sys.argv[2]=='cancel':
    assert select.select([sys.stdin],[],[],3)[0]
    assert sys.stdin.read()==''
    print('@cancelled',flush=True)
    sys.exit(2)
time.sleep(.04)
print('@progress 1 100 100',flush=True)
if sys.argv[2]=='commit': print('@commit',flush=True)
print('fixture|Fixture||/bin/true||',flush=True)
