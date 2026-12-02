#include "lvgl_router.h"
#include <stddef.h>

static void lvgl_router_show_page(lvgl_router_t *router, lvgl_router_page_id_t page)
{
    lv_obj_set_hidden(router->page_roots[page], false);

    router->current_page = page;

    if (router->page_ops[page]->on_show != NULL) {
        router->page_ops[page]->on_show();
    }
}

static void lvgl_router_hide_page(lvgl_router_t *router, lvgl_router_page_id_t page)
{
    if (router->page_ops[page]->on_hide != NULL) {
        router->page_ops[page]->on_hide();
    }

    if (router->page_ops[page]->keep_alive != false) {
        lv_obj_set_hidden(router->page_roots[page], true);
    } else {
        lv_obj_delete(router->page_roots[page]);

        router->page_roots[page] = NULL;
    }
}

lvgl_router_status_t lvgl_router_init(lvgl_router_t *router,
                                      lv_obj_t *page_parent,
                                      uint32_t page_count,
                                      const lvgl_router_page_ops_t *const *page_ops,
                                      lvgl_router_page_id_t initial_page)
{
    uint32_t page_index;
    lv_obj_t *initial_page_root;

    if ((router == NULL) ||
        (page_parent == NULL) ||
        (page_count == 0U) ||
        (page_count > LVGL_ROUTER_MAX_PAGES) ||
        (page_ops == NULL) ||
        (initial_page >= page_count)) {
        return LVGL_ROUTER_ERROR;
    }

    for (page_index = 0U; page_index < page_count; page_index++) {
        if ((page_ops[page_index] == NULL) ||
            (page_ops[page_index]->create == NULL)) {
            return LVGL_ROUTER_ERROR;
        }
    }

    initial_page_root = page_ops[initial_page]->create(page_parent);
    if (initial_page_root == NULL) {
        return LVGL_ROUTER_ERROR;
    }

    router->page_parent = page_parent;
    router->page_count = page_count;
    router->page_ops = page_ops;
    for (page_index = 0U; page_index < LVGL_ROUTER_MAX_PAGES; page_index++) {
        router->page_roots[page_index] = NULL;
    }
    router->back_pages_count = 0U;

    router->page_roots[initial_page] = initial_page_root;

    lvgl_router_show_page(router, initial_page);

    return LVGL_ROUTER_OK;
}

lvgl_router_status_t lvgl_router_goto(lvgl_router_t *router, lvgl_router_page_id_t page)
{
    if ((router == NULL) ||
        (page >= router->page_count)) {
        return LVGL_ROUTER_ERROR;
    }

    if (page == router->current_page) {
        return LVGL_ROUTER_OK;
    }

    if (router->back_pages_count >= LVGL_ROUTER_MAX_BACK_PAGES) {
        return LVGL_ROUTER_BACK_STACK_FULL;
    }

    if (router->page_roots[page] == NULL) {
        router->page_roots[page] = router->page_ops[page]->create(router->page_parent);
        if (router->page_roots[page] == NULL) {
            return LVGL_ROUTER_ERROR;
        }
    }

    router->back_pages[router->back_pages_count] = router->current_page;
    router->back_pages_count++;

    lvgl_router_hide_page(router, router->current_page);
    lvgl_router_show_page(router, page);

    return LVGL_ROUTER_OK;
}

lvgl_router_status_t lvgl_router_back(lvgl_router_t *router)
{
    lvgl_router_page_id_t back_page;

    if (router == NULL) {
        return LVGL_ROUTER_ERROR;
    }

    if (router->back_pages_count == 0U) {
        return LVGL_ROUTER_BACK_STACK_EMPTY;
    }

    back_page = router->back_pages[router->back_pages_count - 1U];
    if (router->page_roots[back_page] == NULL) {
        router->page_roots[back_page] = router->page_ops[back_page]->create(router->page_parent);
        if (router->page_roots[back_page] == NULL) {
            return LVGL_ROUTER_ERROR;
        }
    }

    router->back_pages_count--;

    lvgl_router_hide_page(router, router->current_page);
    lvgl_router_show_page(router, back_page);

    return LVGL_ROUTER_OK;
}

lvgl_router_status_t lvgl_router_reset(lvgl_router_t *router, lvgl_router_page_id_t page)
{
    if ((router == NULL) ||
        (page >= router->page_count)) {
        return LVGL_ROUTER_ERROR;
    }

    if (page == router->current_page) {
        router->back_pages_count = 0U;

        return LVGL_ROUTER_OK;
    }

    if (router->page_roots[page] == NULL) {
        router->page_roots[page] = router->page_ops[page]->create(router->page_parent);
        if (router->page_roots[page] == NULL) {
            return LVGL_ROUTER_ERROR;
        }
    }

    router->back_pages_count = 0U;

    lvgl_router_hide_page(router, router->current_page);
    lvgl_router_show_page(router, page);

    return LVGL_ROUTER_OK;
}

lvgl_router_page_id_t lvgl_router_get_current(const lvgl_router_t *router)
{
    if (router == NULL) {
        return LVGL_ROUTER_MAX_PAGES;
    }

    return router->current_page;
}
