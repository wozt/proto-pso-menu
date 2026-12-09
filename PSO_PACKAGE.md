# PSO application packages — format 1 (0985a)

A `.psoapp` is a ZIP containing `manifest.json`, `bin/` and optional `assets/` regular files. No directory entries, symlinks, install scripts or executable hooks are accepted. Paths use portable ASCII components. Package size is bounded to 512 MiB uncompressed and 4096 payload files.

Example source manifest (the builder generates the `files` map containing each payload's SHA-256 and size):

```json
{
  "format": 1,
  "sdk_abi": 1,
  "id": "runtime-example",
  "name": "PSO Runtime Example",
  "description": "Standalone SDK example",
  "version": "1.0.0",
  "arch": "x86_64",
  "entrypoint": "bin/app",
  "icon": "assets/icon.bmp"
}
```

Supported ELF targets: little-endian x86_64, aarch64 and armv7l. The architecture and ELF type/class are checked; ABI 1 is a format compatibility declaration, not a proof of dynamic linker or libc compatibility. The developer must build against the target SDK and arrange runtime dependencies. The SDK and its shared assets must already be installed on the target.

```sh
python3 tools/pso-package build /path/to/staging /path/to/app.psoapp
python3 tools/pso-package verify /path/to/app.psoapp
python3 tools/pso-package inspect /path/to/app.psoapp
python3 tools/pso-package install /path/to/app.psoapp
```

Installation is per user at `${XDG_DATA_HOME:-$HOME/.local/share}/pso/packages/<id>`. A verified package is extracted in a private staging directory and moved to its final location. Existing packages are not overwritten. Installation does not execute the payload. On POSIX, the installed entrypoint can be launched directly (if dependencies are installed). Package-local resources should be found relative to the application executable; SDK resources remain in the SDK asset directory. The launcher can manually register the printed absolute executable and icon paths using Add application.

SHA-256 detects corruption and inconsistent payloads; a malicious author can regenerate the manifest, so verification is not a signature, trust decision or sandbox. Only execute packages from trusted authors. No root privileges are needed for package installation. Upgrades, uninstall, launcher discovery, signature verification, cross-compilation and CHiQ integration are out of scope for 0985a.
