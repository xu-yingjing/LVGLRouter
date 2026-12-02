# API contract

The declarations live in `src/lvgl_router.h`. No function allocates, no function keeps writable static data, and no function depends on an OS or a device header; the only external dependency is the LVGL object API named by `LVGL_ROUTER_LVGL_INCLUDE`.

Every navigation returns a `lvgl_router_status_t`. `LVGL_ROUTER_OK` means the router is in the requested state when the call returns. `LVGL_ROUTER_ERROR`, `LVGL_ROUTER_BACK_STACK_FULL` and `LVGL_ROUTER_BACK_STACK_EMPTY` mean nothing changed: the current page, the back stack and every visible page are exactly as they were before the call.

The router is not thread-safe. Call every function from the LVGL thread, or hold whatever lock the application uses around LVGL. Page callbacks run synchronously inside the call that triggers them.

## Types

| Type | Values |
| --- | --- |
| `lvgl_router_status_t` | `LVGL_ROUTER_OK`, `LVGL_ROUTER_ERROR`, `LVGL_ROUTER_BACK_STACK_FULL`, `LVGL_ROUTER_BACK_STACK_EMPTY`. |
| `lvgl_router_page_id_t` | `uint32_t` page index. Valid ids are `0` to `page_count - 1`; `LVGL_ROUTER_MAX_PAGES` is returned by `lvgl_router_get_current(NULL)` as an out-of-range marker. |
| `lvgl_router_page_ops_t` | `create`, `on_show`, `on_hide`, `keep_alive` — see below. |
| `lvgl_router_t` | Router state. Treat as opaque; do not read or write its fields. |

## Page ops

```c
typedef struct {
    lv_obj_t *(*create)(lv_obj_t *parent);
    void (*on_show)(void);
    void (*on_hide)(void);
    bool keep_alive;
} lvgl_router_page_ops_t;
```

| Member | Contract |
| --- | --- |
| `create` | Required. Build a page root under `parent` and return it. Must return a non-NULL root on success; a NULL return aborts the navigation. May be called more than once over the application's life when `keep_alive` is false, so it must not assume it runs only once. |
| `on_show` | Optional (`NULL` allowed). Runs after the root is made visible and `current_page` is updated. |
| `on_hide` | Optional (`NULL` allowed). Runs before the root is hidden or deleted, so the page can still touch its own widgets. |

`keep_alive` selects the leave behaviour: `true` hides the root and keeps it for the next visit; `false` deletes the root, so the next visit calls `create` again.

Every entry in the page-ops table passed to `lvgl_router_init()` must be non-NULL and have a non-NULL `create`; the table is validated in full before any page is created.

## lvgl_router_init

```c
lvgl_router_status_t lvgl_router_init(lvgl_router_t *router,
                                      lv_obj_t *page_parent,
                                      uint32_t page_count,
                                      const lvgl_router_page_ops_t *const *page_ops,
                                      lvgl_router_page_id_t initial_page);
```

Validates every argument and the whole page-ops table, creates the initial page and shows it. Returns `LVGL_ROUTER_ERROR` without touching the router when:

- `router`, `page_parent` or `page_ops` is NULL.
- `page_count` is zero or greater than `LVGL_ROUTER_MAX_PAGES`.
- `initial_page` is `>= page_count`.
- Any table entry is NULL or has a NULL `create`.
- The initial page's `create` returns NULL.

`page_parent` is owned by the application; the router never creates or deletes it.

## lvgl_router_goto

```c
lvgl_router_status_t lvgl_router_goto(lvgl_router_t *router, lvgl_router_page_id_t page);
```

Shows `page` and pushes the current page onto the back stack.

- Returns `LVGL_ROUTER_ERROR` when `router` is NULL or `page >= page_count`.
- Returns `LVGL_ROUTER_OK` without change when `page` is already current.
- Returns `LVGL_ROUTER_BACK_STACK_FULL` when the stack already holds `LVGL_ROUTER_MAX_BACK_PAGES` entries; nothing is overwritten.
- Creates the target page on first use. A NULL root returns `LVGL_ROUTER_ERROR` with the back stack, current page and visible pages unchanged.
- On success: push, `on_hide` on the old page, hide or delete it, show the new page, `on_show` on the new page.

## lvgl_router_back

```c
lvgl_router_status_t lvgl_router_back(lvgl_router_t *router);
```

Pops the back stack and returns to that page.

- Returns `LVGL_ROUTER_ERROR` when `router` is NULL.
- Returns `LVGL_ROUTER_BACK_STACK_EMPTY` when the stack is empty.
- Recreates the target page when it had been released. A NULL root returns `LVGL_ROUTER_ERROR` with the stack and current page unchanged.
- On success: pop, `on_hide` on the current page, hide or delete it, show the target, `on_show` on the target.

## lvgl_router_reset

```c
lvgl_router_status_t lvgl_router_reset(lvgl_router_t *router, lvgl_router_page_id_t page);
```

Clears the back stack and shows `page`.

- Returns `LVGL_ROUTER_ERROR` when `router` is NULL or `page >= page_count`.
- When `page` is already current, clears the back stack and returns `LVGL_ROUTER_OK` without re-running `on_show`.
- Creates the target page on first use. A NULL root returns `LVGL_ROUTER_ERROR` with the stack and current page unchanged.
- On success: clear the stack, `on_hide` on the current page, hide or delete it, show the target, `on_show` on the target.

## lvgl_router_get_current

```c
lvgl_router_page_id_t lvgl_router_get_current(const lvgl_router_t *router);
```

Returns the current page id, or `LVGL_ROUTER_MAX_PAGES` when `router` is NULL. The return value is always a valid page id after a successful `lvgl_router_init()`.

## Failure summary

The following conditions return a non-`OK` status with no state change:

- A NULL router on any call.
- A page id `>= page_count` for `goto` or `reset`.
- A full back stack for `goto`.
- An empty back stack for `back`.
- A page `create` that returns NULL during `goto`, `back` or `reset`.
- Any invalid argument or table entry during `lvgl_router_init()`.
