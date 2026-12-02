# lvgl_router

Page router for LVGL 9 applications: show one page at a time inside a parent container, navigate forward, go back, or reset to a page, with a bounded back stack and optional page lifetime hooks. No OS dependency, no dynamic allocation and no writable static data.

The application owns the pages. Each page supplies a `create` callback that builds a root object under the router's `page_parent` and optional `on_show` / `on_hide` callbacks. The router creates the initial page, toggles page visibility, keeps the pages that ask for it alive across navigation, and rejects a navigation that cannot complete instead of leaving the state half-changed.

## Scope

Supported:

- A single visible page per router, implemented by showing and hiding the page roots inside one parent container.
- `lvgl_router_goto()` with a bounded back stack; a full stack is reported, not silently overwritten.
- `lvgl_router_back()` that returns to the previous page, recreating it when it was released.
- `lvgl_router_reset()` that clears the back history and lands on a page, including a no-op reset to the current page.
- Per-page `keep_alive`: kept pages are hidden and reused, released pages are deleted and rebuilt on the next visit.
- `on_show` / `on_hide` callbacks for start/stop work tied to page visibility.
- Page creation only when a page is first needed; a create failure aborts the navigation with no state change.

Not supplied, by design:

- Page transition animations. Switching is synchronous; a page is fully shown or fully hidden when a call returns.
- A deferred or queued navigation model. Every call acts immediately on the caller's context.
- Widget or layout helpers, theming, focus/group handling or input routing.
- Locking. The router assumes it runs on the LVGL thread; the caller serialises access.

## Quick start

Create an application-owned `lvgl_router_config.h` on the include path. The header is required even if it only contains an include guard; omitted settings fall back to the defaults in `src/lvgl_router.h`. A typical file overrides all three settings:

```c
#ifndef LVGL_ROUTER_CONFIG_H
#define LVGL_ROUTER_CONFIG_H

#define LVGL_ROUTER_LVGL_INCLUDE "lvgl.h"
#define LVGL_ROUTER_MAX_PAGES (16U)
#define LVGL_ROUTER_MAX_BACK_PAGES (4U)

#endif
```

Compile `src/lvgl_router.c` and add `src/` and the application's configuration directory to the include paths. Then describe the pages and start the router:

```c
#include "lvgl_router.h"

static lvgl_router_t router;

static lv_obj_t *home_create(lv_obj_t *parent)
{
    lv_obj_t *root = lv_obj_create(parent);
    /* ... build the home page under root ... */
    return root;
}

static void home_show(void) { /* page became visible */ }
static void home_hide(void) { /* page left the screen */ }

static const lvgl_router_page_ops_t home_ops = {
    .create = home_create,
    .on_show = home_show,
    .on_hide = home_hide,
    .keep_alive = true,
};

static const lvgl_router_page_ops_t *const page_table[] = { &home_ops, /* ... */ };

void ui_init(lv_obj_t *page_parent)
{
    (void)lvgl_router_init(&router, page_parent, 1U, page_table, 0U);
}
```

`page_parent` is a container the application creates, typically a full-size transparent object on the active screen. The router never creates or deletes it.

```c
lvgl_router_goto(&router, 1U);   /* push the current page, show page 1 */
lvgl_router_back(&router);       /* return to the previous page */
lvgl_router_reset(&router, 0U);  /* clear history, show page 0 */
```

Each call returns a `lvgl_router_status_t`. `LVGL_ROUTER_OK` means the navigation happened (or was already satisfied). The other values report why nothing changed; see [doc/api.md](doc/api.md).

## Page lifetime

| Setting | On leave | On return |
| --- | --- | --- |
| `keep_alive = true` | `on_hide`, then the root is hidden | root is shown again; `on_show` runs |
| `keep_alive = false` | `on_hide`, then the root is deleted | `create` runs again; `on_show` runs |

The initial page is created by `lvgl_router_init()`. Any other page is created the first time a navigation targets it. A page that is released is rebuilt from its `create` callback, so `create` must be safe to call more than once over the life of the application.

`on_show` runs after the root is made visible and `current_page` is updated. `on_hide` runs before the root is hidden or deleted, so a page can still read its own widgets there.

## Navigation rules

- `goto` and `reset` reject an unknown page id with `LVGL_ROUTER_ERROR`.
- `goto` to the current page returns `LVGL_ROUTER_OK` and changes nothing.
- `goto` with a full back stack returns `LVGL_ROUTER_BACK_STACK_FULL`; the stack is not overwritten.
- `back` with an empty stack returns `LVGL_ROUTER_BACK_STACK_EMPTY`.
- `reset` to the current page clears the back stack and returns `LVGL_ROUTER_OK` without re-running `on_show`.
- A page `create` that returns NULL aborts the call with `LVGL_ROUTER_ERROR`; the back stack, the current page and every visible page are unchanged.

The back stack records the page left behind on each `goto` or `back` that actually switches pages. `reset` clears it.

## Configuration

The header is required even if it only contains an include guard; omitted settings fall back to the defaults in `src/lvgl_router.h`. [src/lvgl_router_config_template.h](src/lvgl_router_config_template.h) can be copied into the application's configuration directory and renamed to `lvgl_router_config.h`; remove its outer `#if 0` and matching final `#endif` to activate the settings.

| Setting | Default | Contract |
| --- | --- | --- |
| `LVGL_ROUTER_LVGL_INCLUDE` | `"lvgl.h"` | Header included for the LVGL object types. Point it at the application's LVGL entry header. |
| `LVGL_ROUTER_MAX_PAGES` | `16U` | Page-root slots per router. The `page_count` passed to `lvgl_router_init()` must be at most this value. |
| `LVGL_ROUTER_MAX_BACK_PAGES` | `4U` | Back-stack depth. Must be at most 255 because the stack counter is a `uint8_t`. |

## Layout

```text
src/        lvgl_router.c, lvgl_router.h, lvgl_router_config_template.h
examples/   lvgl_router_demo.c, lvgl_router_config.h, lvgl_stub.h
doc/        api.md
build.sh    strict-warning compile check, no hardware involved
```

The standalone packaging starts at 0.1.0; release history is in [CHANGELOG.md](CHANGELOG.md).

## Verification

From the repository root, with a C99 compiler available:

```sh
sh build.sh
```

The script compiles the library and the demo separately with `-std=c99 -Wall -Wextra -Wpedantic -Wconversion -Wsign-conversion -Wshadow -Wundef -Wwrite-strings -Werror` in a temporary directory, then removes the temporary files. It does not link or execute them. `CC` selects the compiler and `CFLAGS` adds flags, for example:

```sh
CC=armclang CFLAGS="--target=arm-arm-none-eabi -mcpu=cortex-m4 -mthumb" sh build.sh
```

[examples/lvgl_router_demo.c](examples/lvgl_router_demo.c) is a self-checking host demo. It links against the real router and a small LVGL object stub ([examples/lvgl_stub.h](examples/lvgl_stub.h)), so the whole state machine runs without LVGL or hardware. On a host with a native C compiler:

```sh
cc -std=c99 -O2 -Wall -Wextra -Isrc -Iexamples \
    src/lvgl_router.c examples/lvgl_router_demo.c -o build/lvgl_router_demo
./build/lvgl_router_demo
```

The demo returns zero on success. It covers init validation, forward navigation, the back stack and its full/empty edges, released-page recreation on `back`, `keep_alive` hiding versus deletion, and `reset` including the same-page no-op.

## License

BSD 3-Clause, see [LICENSE](LICENSE).
