#ifndef LVGL_ROUTER_H
#define LVGL_ROUTER_H

#include "lvgl_router_config.h"

#ifndef LVGL_ROUTER_LVGL_INCLUDE
#define LVGL_ROUTER_LVGL_INCLUDE "lvgl.h"
#endif

#ifndef LVGL_ROUTER_MAX_PAGES
#define LVGL_ROUTER_MAX_PAGES (16U)
#endif

#ifndef LVGL_ROUTER_MAX_BACK_PAGES
#define LVGL_ROUTER_MAX_BACK_PAGES (4U)
#endif

#include LVGL_ROUTER_LVGL_INCLUDE
#include <stdint.h>
#include <stdbool.h>

typedef enum {
    LVGL_ROUTER_OK = 0U,
    LVGL_ROUTER_ERROR,
    LVGL_ROUTER_BACK_STACK_FULL,
    LVGL_ROUTER_BACK_STACK_EMPTY,
} lvgl_router_status_t;

typedef struct {
    lv_obj_t *(*create)(lv_obj_t *parent);
    void (*on_show)(void);
    void (*on_hide)(void);
    bool keep_alive;
} lvgl_router_page_ops_t;

typedef uint32_t lvgl_router_page_id_t;

typedef struct {
    lv_obj_t *page_parent;
    uint32_t page_count;
    const lvgl_router_page_ops_t *const *page_ops;
    lv_obj_t *page_roots[LVGL_ROUTER_MAX_PAGES];
    lvgl_router_page_id_t back_pages[LVGL_ROUTER_MAX_BACK_PAGES];
    uint32_t back_pages_count;
    lvgl_router_page_id_t current_page;
} lvgl_router_t;

lvgl_router_status_t lvgl_router_init(lvgl_router_t *router,
                                      lv_obj_t *page_parent,
                                      uint32_t page_count,
                                      const lvgl_router_page_ops_t *const *page_ops,
                                      lvgl_router_page_id_t initial_page);

lvgl_router_status_t lvgl_router_goto(lvgl_router_t *router, lvgl_router_page_id_t page);

lvgl_router_status_t lvgl_router_back(lvgl_router_t *router);

lvgl_router_status_t lvgl_router_reset(lvgl_router_t *router, lvgl_router_page_id_t page);

lvgl_router_page_id_t lvgl_router_get_current(const lvgl_router_t *router);

#endif
