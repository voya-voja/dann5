# scripts

Everything here works the same on Windows, macOS and Linux: `.ps1` for
PowerShell, `.sh` for bash and zsh, one `.bat` for cmd.

The **shell scripts are pinned to LF** in `.gitattributes`. The repository
holds them as LF, but the root's `* text=auto` converts them to CRLF when
they are checked out on Windows, and a `.sh` with CRLF fails under Git
Bash or WSL, and fails again if the Windows working copy is copied to a
Mac: `source` reads a path with a carriage return on the end and reports
"No such file or directory". `*.sh text eol=lf` stops that.

## The environment

One environment holds everything: dann5 with its `d5`, `d5o` and `d5q`
modules, D-Wave Ocean for Chapters 4.5 to 4.8, Qiskit for Chapter 5, and
JupyterLab. It lives at `~/Envs/dann5` (`%USERPROFILE%\Envs\dann5`), and
`DANN5_VENV` overrides that.

dann5 itself is **not** installed from PyPI. It is built from this
repository and installed into the environment, so that what you run is
the code you are working on.

| | Windows (PowerShell) | macOS / Linux |
|---|---|---|
| create it | `.\scripts\venv-create.ps1` | `scripts/venv-create.sh` |
| activate it | `. .\scripts\activate.ps1` | `source scripts/activate.sh` |
| build and install dann5 | `.\scripts\pypi-install-local.ps1` | `scripts/pypi-install-local.sh` |
| open the notebooks | `.\scripts\jupyter.ps1` | `scripts/jupyter.sh` |
| run the tests | `.\scripts\test.ps1` | `scripts/test.sh` |
| build the package | `.\scripts\pypi-build.ps1` | `scripts/pypi-build.sh` |
| stage the built modules | `.\scripts\stage-modules.ps1` | `scripts/stage-modules.sh` |
| upload to PyPI | `.\scripts\pypi-deploy.ps1 4.0.0` | `scripts/pypi-deploy.sh 4.0.0` |

`stage-modules` copies the `d5`, `d5o` and `d5q` modules out of `build/`
into `pypi_package/dann5`, emptying it of modules first. `pypi-build` calls
it, so you rarely run it yourself.

`activate` has to be **sourced**, not run — a script runs in a shell of
its own, and activating an environment there leaves your shell untouched.
In PowerShell that is the leading dot: `. .\scripts\activate.ps1`. In cmd,
`scripts\activate.bat`.

If PowerShell refuses to run a script, allow local ones once, for your
account only: `Set-ExecutionPolicy -Scope CurrentUser RemoteSigned`.

## First time on a machine

```
scripts/venv-create.sh            # or .\scripts\venv-create.ps1
source scripts/activate.sh        # or . .\scripts\activate.ps1
cmake -S . -B build && cmake --build build
scripts/pypi-install-local.sh     # builds the wheel and installs it
scripts/test.sh                   # C++ and Python
scripts/jupyter.sh                # the notebooks
```

Python 3.11 to 3.13; `venv-create` refuses anything else.

## Packaging

`pypi-build` **empties `pypi_package/dist` first**. `dist` is in
`.gitignore`, so it survives branch switches and re-clones of the working
tree, and `twine upload dist/*` uploads every file in it — an old wheel
left there goes up with the new one. `pypi-deploy` takes the version as an
argument and uploads only that version's two files, for the same reason.

**No token goes in this repository, ever.** twine reads it from
`~/.pypirc` (`%USERPROFILE%\.pypirc`), or from `TWINE_USERNAME=__token__`
and `TWINE_PASSWORD` in the environment.

**No compiled module goes in this repository either.** `d5`, `d5o` and
`d5q` are build output: `.gitignore` keeps them out of
`pypi_package/dann5`, and the wheels of a release are built by
`.github/workflows/wheels.yml`, one per platform per Python version. What
`pypi-build` makes locally is for testing on this machine.

One wheel is one platform and one Python version, and setup.py tags it
that way (`BinaryDistribution`). Before this, setup.py had no
`ext_modules`, so every wheel was tagged `py3-none-any` -- a wheel that
claims to work everywhere while carrying one Python version's binaries for
three platforms at once. It installed anywhere and imported nowhere but
the machine it was built on.

### Releasing

1. Tag `4.0.0` and push, or run the **wheels** workflow by hand.
2. Download the `dann5-wheels` artifact; put the nine `.whl` files in
   `pypi_package/dist`, with the source distribution from `pypi-build`.
3. `scripts/pypi-deploy.sh 4.0.0`, which checks them and asks before it
   uploads. Nothing uploads to PyPI without a person saying so.

## What these replaced

`ad5`, `ad5o`, `jnb`, `pypi_deploy` and `pypi_local`, in `.bat` and `.sh`,
written between December 2021 and April 2024. They assumed two
environments named `d5` and `d5o` from when `d5o` was the project's name,
knew nothing of `d5q`, could not create an environment, had an argument-handling
bug in `pypi_local.sh`, and neither `pypi` script emptied `dist` before
building or named the version it uploaded.
