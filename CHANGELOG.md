# Changelog

## 0.1.0

Initial standalone packaging of the in-tree LVGL page router.

- `lvgl_router_init()` takes a parent container, a page-count, a page-ops table and an initial page, validates the whole table and creates only the initial page. A failure leaves the router uninitialised.
- `lvgl_router_goto()` pushes the current page onto a bounded back stack and shows the target, creating it on first use. A full stack returns `LVGL_ROUTER_BACK_STACK_FULL` instead of overwriting an entry.
- `lvgl_router_back()` pops the back stack and returns to the previous page, recreating it when it had been released.
- `lvgl_router_reset()` clears the back history and lands on a page; a reset to the current page clears the stack without re-running the page's `on_show`.
- Per-page `keep_alive` selects between hiding a page root and deleting it on leave; a released page is rebuilt from its `create` callback on the next visit.
- `on_show` runs after the page becomes visible and `current_page` is updated; `on_hide` runs before the root is hidden or deleted.
- Failed page creation, an unknown page id, a full back stack and an empty back stack all abort with a status and leave the current page, the back stack and every visible page unchanged.
- New for the standalone release: `README.md`, `LICENSE`, `doc/api.md`, `examples/lvgl_router_demo.c` with an LVGL object stub, and `build.sh`. The files under `src/` are copied from the in-tree module.
- Known gaps, by design: synchronous page switching with no transition animation; immediate (non-deferred) navigation; no widget, layout, theme, focus or input helpers; and no internal locking. The back-stack counter is a `uint8_t`, so `LVGL_ROUTER_MAX_BACK_PAGES` must be at most 255.
