# MiniMath — FunKey S native prototype

This is a C/SDL 1.2 port for the 240×240 FunKey S, intended as an offline math practice tool. This ZIP contains SOURCE, not an already compiled OPK. The C math engine passed host-side tests; the official SDK was unavailable in the creation environment, so the ARM build, package, controls and on-device rendering have not yet been tested. No firmware modifications are necessary.

## Easiest build from a Mac (GitHub Actions)
1. Unzip `MiniMath-FunKey-source.zip`.
2. Create a new private repository at https://github.com/new named `minimath-funkey`. Do not initialize it with a README.
3. Open Terminal and type `cd ` (with a trailing space), then drag the unzipped `MiniMath-FunKey` folder into Terminal and press Return. Run the following (replace YOURNAME with your GitHub username):

```
git init -b main
git add -A
git commit -m "MiniMath FunKey prototype"
git remote add origin https://github.com/YOURNAME/minimath-funkey.git
git push -u origin main
```

GitHub authentication may be required. Use GitHub Desktop or a personal access token if prompted; do not put tokens in this project's source. GitHub Desktop can publish the local repository as an alternative to the commands. Keep the hidden `.github/workflows/build.yml` file in the repository; it builds automatically on push, or use Actions > Build FunKey S OPK > Run workflow. The workflow downloads the official FunKey OS 2.3.0 SDK and compiles the app, then packages it as SquashFS. It is not a pre-verified build; check the Actions log if it fails. After a successful run, download the `MiniMath-FunKey-OPK` artifact and unzip it to get `MiniMath_funkey-s.opk`.

## Alternative: Linux build
Download the matching SDK from https://github.com/FunKey-Project/FunKey-OS/releases (the script targets 2.3.0), extract and relocate it as described at https://doc.funkey-project.com/developer_guide/tutorials/build_system/build_program_using_sdk/. In Ubuntu/Debian, install `squashfs-tools`, `gcc`, `file`. Run `bash test.sh`, then `bash build.sh /absolute/path/to/FunKey-sdk-2.3.0`. Output: `build/MiniMath_funkey-s.opk`.

## Install on the FunKey S after successful compilation
Connect over USB, Menu > Mount USB, confirm. Copy `MiniMath_funkey-s.opk` to the `Applications` folder in the mounted drive (create it if absent). Eject on the Mac, then Eject USB on FunKey. Switch to GMenu2X launcher via the device menu and open MiniMath in Applications. Do not rename this ZIP to OPK. No system partition is modified. If the app fails to open, remove the OPK; check the SDK version and launcher.

## Interface
D-pad moves around keyboard, A selects, B deletes, Start sends. Keyboard bottom row changes pages (numbers, letters, command phrases); SEND also submits. In reading mode, up/down scroll, A/B/Start opens the keyboard again. Escape exits if available; standard system menu still applies. Key mapping is provisional and needs on-device verification. Desktop SDL keyboard alternatives: arrow keys, Z/Space/left Ctrl select, X/Backspace/left Alt delete, Return sends, Tab changes pages, Esc exits.

## Math coverage
- One-variable linear and quadratic equations with numeric coefficients, including previously stored numeric variables (let a=3).
- Sine/cosine/tangent equations polynomial up to second degree in one trig function with a shared linear argument, including phase offsets. Multiple solutions, interval endpoints and periodic general solution families.
- Radians and degrees; use `use degrees`/`use radians` or add `in degrees`.
- Common phrasing: solve, find all solutions of, on [a,b), from a to b, between a and b, for x, no decimals. Use parentheses after functions. `all solutions` repeats the last equation without an interval.
- Common rational and pi-multiple results are recognized numerically. **This is not a full symbolic CAS.** The engine uses floating point and rational recognition, so a near-rational result may be formatted as rational; other results have a `~` marker. It cannot guarantee exactness, solve arbitrary combinations of trig functions, give general symbolic parameter formulas, derive full step-by-step proofs, or understand arbitrary prose. `show steps` currently repeats the result; it does not generate a derivation. Unrecognized syntax is rejected rather than intentionally guessed. The earlier desktop Python/SymPy engine is not included in this native build.

Try `solve 2sin(x)^2=1 on [0,2*pi)`, `solve cos(x)=-sqrt(2)/2 on [0,2*pi)`, or `solve sin(2x)=0`.

Host tests: `bash test.sh` (requires GCC); the GUI requires SDL 1.2 headers and libraries. Test results are not proof of on-device compatibility. Use the assistant for practice or when such calculators are permitted.
