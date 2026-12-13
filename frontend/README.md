# Frontend starter

This React app mounts in the X-Plane avionics browser. Its screen is intentionally blank: `src/App.tsx` returns `null`, the page components and stylesheets are empty, and there are no UI assets.

## Commands

Run these from this directory:

- `pnpm run dev` starts the Vite development server.
- `pnpm run build` creates the self-contained production page in `dist/`.
- `pnpm run deploy` builds the frontend and native plugin, then deploys to the aircraft folder in `AIRCRAFT_DIR`. See [`../README.md`](../README.md).
- `pnpm run lint` runs oxlint.

## X-Plane bridge

The C++ plugin registers `xplane.getDataref`, `xplane.setDataref`, and `xplane.efbDebug` browser functions. `src/dataref.ts` wraps the dataref calls and provides `DatarefPoller` for subscriptions. The plugin resolves dataref handles through XPLM and services browser requests on the simulator side.

## Add your UI

- `src/App.tsx`: replace the blank app component with your application shell.
- `src/pages/`: empty page files ready for your screens.
- `src/index.css` and `src/index_dark.css`: empty global style sheets.
- `src/dataref.ts`: browser-to-plugin data access helpers.
- `vite.config.ts`: React and single-file production bundling.

For example, a screen can read a numeric dataref with `getDataref('sim/your/dataref')` and write one with `setDataref('sim/your/dataref', value)`. Replace the example path with a dataref available in your target aircraft; reads return `null` when X-Plane cannot provide a value. `DatarefPoller` is available for values that should update repeatedly.
