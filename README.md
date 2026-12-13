# CEF Bay

<<<<<<< HEAD
![GitHub stars](https://shields.io)
![GitHub issues](https://shields.io)
![GitHub pull requests](https://shields.io)
![Last commit](https://shields.io)
![Contributors](https://shields.io)
![License](https://shields.io)
=======
![GitHub stars](https://img.shields.io/github/stars/lukaskoledic/cefbay?style=for-the-badge)
![GitHub issues](https://img.shields.io/github/issues/lukaskoledic/cefbay?style=for-the-badge)
![GitHub pull requests](https://img.shields.io/github/issues-pr/lukaskoledic/cefbay?style=for-the-badge)
![Last commit](https://img.shields.io/github/last-commit/lukaskoledic/cefbay?style=for-the-badge)
![Contributors](https://img.shields.io/github/contributors/lukaskoledic/cefbay?style=for-the-badge)
![License](https://img.shields.io/github/license/lukaskoledic/cefbay?style=for-the-badge)
>>>>>>> 04a1533 (chore: update Github badges)

A reusable X-Plane EFB starter built with the XPLM 4.4 avionics browser API, C++, React, and TypeScript. It separates the plugin and frontend from any one aircraft so the same starting point can be adapted to other aircraft projects.

## Structure

- `src/` — native XPLM plugin. It creates the avionics device and connects browser calls to X-Plane datarefs.
- `frontend/` — React EFB interface. The production build is bundled into one HTML page for the avionics browser.
- `SDK/` — X-Plane SDK 4.4.0 headers and libraries used by default. See `SDK/README.txt` and `SDK/license.txt`.
- `CMakeLists.txt` — native plugin build configuration.

## Build and deploy on macOS

Install Xcode Command Line Tools, CMake, Python 3, `rsync`, and `pnpm`. From `frontend/`, point `AIRCRAFT_DIR` to the aircraft folder you want to deploy into:

```sh
AIRCRAFT_DIR="/path/to/Your Aircraft" pnpm run deploy
```

The command installs the locked frontend dependencies, builds the single-page React app, compiles a universal macOS plugin, and copies the result to:

```text
<AIRCRAFT_DIR>/plugins/EFB/
```

The target aircraft folder is required. The script does not assume or create an aircraft, and it does not copy files to an X-Plane installation. To use another compatible SDK, set `XPLANE_SDK_DIR` to its root folder before running deploy.

For UI-only development, run `pnpm run dev` in `frontend/`. Use `pnpm run build` to build the frontend without compiling or deploying the native plugin; `pnpm run lint` checks the frontend source.

## Aircraft integration

The aircraft must bind an avionics screen to the plugin's device ID, `EFB`, and provide a cockpit display surface with matching geometry. That aircraft-specific cockpit-object and screen binding is intentionally outside this starter. Use the X-Plane SDK avionics documentation and the target aircraft's cockpit setup as the integration reference.

## Adapting the starter

1. Integrate and bind the `EFB` avionics device in the target aircraft.
2. Add screens under `frontend/src/pages/` and use `frontend/src/dataref.ts` for dataref access and subscriptions.
3. Add native plugin behavior in `src/plugin.cpp` and `src/plugin.hpp` when browser-side code needs another XPLM capability.
4. Deploy with `AIRCRAFT_DIR` set to the intended aircraft folder.

The frontend is intentionally blank and contains no aircraft-specific screens or UI assets. Start by editing `frontend/src/App.tsx`; it currently returns `null`. The plugin signature starts as `org.example.cefbay`; replace it with a unique reverse-domain identifier you control before release. The avionics device ID (`EFB`) is separate and must match the target aircraft's cockpit binding.

The browser bridge exposes numeric dataref reads and writes plus a debug callback. `frontend/src/dataref.ts` contains the typed frontend helpers; the matching XPLM callbacks are in `src/plugin.cpp`. Use only datarefs that exist for the target simulator and aircraft, and handle `null` when a read is unavailable.

## License

The project code in this folder, excluding `SDK/`, is licensed under the MIT License in `LICENSE`. The bundled X-Plane SDK remains under its separate terms in `SDK/license.txt`.

The deploy script currently targets macOS and XPLM 4.4.0. Other operating systems need platform-specific build and plugin output settings.
