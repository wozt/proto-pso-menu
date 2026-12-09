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

## 0985d: asynchronous operations (format unchanged)

The TV launcher polls the Python helper's stdout and child status without blocking the SDL loop. The UI shows actual uncompressed bytes hashed or extracted in each phase, not a guessed total for the whole transaction. Final rename/registry/cleanup work has an indeterminate indicator. The launcher can cancel by closing the helper's stdin pipe before the commit barrier. It never kills a helper mid-rename. A normal window close drains the child and rolls back an operation that has not been registered. A power loss or SIGKILL may leave a pending transaction for explicit recovery.

New installs use `.newtxn-<id>` markers until the launcher registry is committed. Importing an already installed matching package is a no-op on rollback. Updates and removals retain the 0985c `.pending-<id>` backup. If registry persistence fails, the launcher requests rollback. If cleanup/rollback itself fails, the UI explicitly reports a pending recovery. Preferences outside the package directory are never deleted. External concurrent launches and force-killed processes are not fully controllable; the `/proc` check remains best-effort.

CLI examples:

```sh
python3 tools/pso-package update app-1.1.0.psoapp app-id
python3 tools/pso-package update app-1.0.0.psoapp app-id --allow-downgrade
python3 tools/pso-package verify-installed app-id
python3 tools/pso-package uninstall app-id
```

Versions compare numeric core components and prerelease identifiers. Downgrades require explicit opt-in; reinstalling the same version via update is still rejected. The launcher exposes an unchecked Allow downgrade toggle. Its preview binds the confirmed manifest (including payload hashes) to the install/update request; replacing the archive after preview causes rejection. This is integrity checking only, not author authentication or sandboxing. Package format 1 remains unchanged, and no signing system or cryptographic dependency is introduced.

The Information popup reads declared metadata only; full installed integrity is checked before updates/removal or by `verify-installed`. For an interrupted transaction, after checking the registry and ensuring the app is stopped, use `launcher-rollback` / `launcher-finalize` for `.pending-<id>`, or `launcher-install-abort` / `launcher-install-finish` for `.newtxn-<id>`. Do not manually delete backups unless recovery is no longer needed. No automatic crash recovery is claimed.
